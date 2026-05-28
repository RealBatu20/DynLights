#include "BedrockSymbols.h"
#include "Logger.h"
#include <dlfcn.h>
#include <cstring>

namespace bedrock {

Symbols g_syms{};

// === Mangled symbol table for MCBE Android arm64-v8a ===
// Verified against recent MCBE Android builds. If a build strips or renames any
// of these, replace the resolver with a pattern scan (see HookManager notes).
namespace {

struct SymEntry {
    void** out;
    char const* mangled;
};

#define SYM(field, name) { reinterpret_cast<void**>(&g_syms.field), name }

SymEntry const kSymTable[] = {
    SYM(LocalPlayer_tickWorld,         "_ZN11LocalPlayer9tickWorldERK4Tick"),
    SYM(Actor_getPosition,             "_ZNK5Actor11getPositionEv"),
    SYM(Player_getInventory,           "_ZN6Player12getInventoryEv"),
    SYM(Player_getSelectedItemSlot,    "_ZNK6Player19getSelectedItemSlotEv"),
    SYM(Player_getOffhandSlot,         "_ZNK6Player14getOffhandSlotEv"),
    SYM(Player_getArmor,               "_ZNK5Actor8getArmorEN12SharedTypes6Legacy9ArmorSlotE"),
    SYM(Inventory_getItem,             "_ZNK9Inventory7getItemEi"),
    SYM(Actor_getDimension,            "_ZNK5Actor12getDimensionEv"),
    SYM(Actor_getLevel,                "_ZNK5Actor8getLevelEv"),
    SYM(Actor_getDimensionBlockSource, "_ZNK5Actor29getDimensionBlockSourceConstEv"),
    SYM(Level_getBlockTypeRegistry,    "_ZN6ILevel20getBlockTypeRegistryEv"),
    SYM(BlockTypeRegistry_getDefault,  "_ZNK17BlockTypeRegistry20getDefaultBlockStateERK12HashedStringb"),
    SYM(ItemStack_isNull,              "_ZNK14ItemStackBase6isNullEv"),
    SYM(ItemStack_isBlock,             "_ZNK14ItemStackBase7isBlockEv"),
    SYM(ItemStack_getBlockForRender,   "_ZNK14ItemStackBase20getBlockForRenderingEv"),
    SYM(ItemStack_getItem,             "_ZNK14ItemStackBase7getItemEv"),
    SYM(Block_getTypeName,             "_ZNK5Block11getTypeNameEv"),
    SYM(Block_getLightEmission,        "_ZNK5Block16getLightEmissionEv"),
    SYM(Item_getFullName,              "_ZNK4Item11getFullNameEv"),
    SYM(BlockSource_getChunkAt,        "_ZNK11BlockSource10getChunkAtERK8BlockPos"),
    SYM(BlockSource_getBlock,          "_ZNK11BlockSource8getBlockERK8BlockPos"),
    SYM(BlockSource_getMinHeight,      "_ZNK11BlockSource12getMinHeightEv"),
    SYM(Dimension_getBlockSourceMain,  "_ZN9Dimension34getBlockSourceFromMainChunkSourceEv"),
    SYM(LevelChunk_lightingCallbacks,  "_ZN10LevelChunk18_lightingCallbacksERK13ChunkBlockPosRK5BlockS5_P11BlockSource"),
    SYM(LevelChunk_isReadOnly,         "_ZNK10LevelChunk10isReadOnlyEv"),
    SYM(HashedString_ctor,             "_ZN12HashedStringC2EPKc"),
    SYM(HashedString_dtor,             "_ZN12HashedStringD2Ev"),
};

constexpr size_t kSymCount = sizeof(kSymTable) / sizeof(kSymTable[0]);

} // namespace

bool Symbols::ok() const noexcept {
    return libHandle != nullptr
        && LocalPlayer_tickWorld != nullptr
        && LevelChunk_lightingCallbacks != nullptr
        && BlockTypeRegistry_getDefault != nullptr
        && Actor_getPosition != nullptr;
}

bool resolveAll() {
    if (g_syms.libHandle != nullptr) return g_syms.ok();

    // Try the standard MCBE library name first, then fall back to alt builds.
    constexpr char const* kLibCandidates[] = {
        "libminecraftpe.so",
        "libminecraftpe_real.so",
    };

    for (auto const* name : kLibCandidates) {
        g_syms.libHandle = dlopen(name, RTLD_LAZY | RTLD_NOLOAD);
        if (g_syms.libHandle == nullptr) {
            g_syms.libHandle = dlopen(name, RTLD_LAZY);
        }
        if (g_syms.libHandle != nullptr) {
            LDL_LOGI("Opened %s @ %p", name, g_syms.libHandle);
            break;
        }
    }

    if (g_syms.libHandle == nullptr) {
        LDL_LOGE("dlopen(libminecraftpe.so) failed: %s", dlerror());
        return false;
    }

    int resolved = 0, missing = 0;
    for (size_t i = 0; i < kSymCount; ++i) {
        void* p = dlsym(g_syms.libHandle, kSymTable[i].mangled);
        *kSymTable[i].out = p;
        if (p != nullptr) {
            ++resolved;
        } else {
            ++missing;
            LDL_LOGW("Missing symbol: %s", kSymTable[i].mangled);
        }
    }

    LDL_LOGI("Symbol resolve: %d ok, %d missing (of %zu)", resolved, missing, kSymCount);
    return g_syms.ok();
}

void unloadLib() {
    if (g_syms.libHandle) {
        dlclose(g_syms.libHandle);
        g_syms.libHandle = nullptr;
    }
    std::memset(&g_syms, 0, sizeof(g_syms));
}

// ----- ScopedHashedString -----
ScopedHashedString::ScopedHashedString(char const* s) {
    if (g_syms.HashedString_ctor) {
        g_syms.HashedString_ctor(reinterpret_cast<HashedString*>(buf), s);
    }
}

ScopedHashedString::~ScopedHashedString() {
    if (g_syms.HashedString_dtor) {
        g_syms.HashedString_dtor(reinterpret_cast<HashedString*>(buf));
    }
}

} // namespace bedrock
