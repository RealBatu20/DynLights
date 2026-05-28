#include "DynamicLight.h"
#include "BedrockSymbols.h"
#include "Logger.h"

#include <atomic>
#include <cmath>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>

namespace mod {

namespace {

inline constexpr std::string_view kShieldItemName       = "minecraft:shield";
inline constexpr std::string_view kMiningHelmetItemName = "minecraft:golden_helmet";
inline constexpr std::string_view kPumpkinBlockName     = "minecraft:lit_pumpkin";
inline constexpr float            kTrailingLightKeepDistance = 1.05F;

struct LightCandidate {
    uchar       brightness = 0;
    std::string fakeBlockName;
    int         priority = 0;

    [[nodiscard]] bool isActive() const {
        return brightness > 0 && !fakeBlockName.empty();
    }
};

struct AppliedLightState {
    Dimension*  dimension = nullptr;
    ILevel*     level     = nullptr;
    BlockPos    position{};
    std::string fakeBlockName;
    uchar       brightness = 0;

    [[nodiscard]] bool isActive() const {
        return dimension && level && !fakeBlockName.empty() && brightness > 0;
    }
};

// Shared state, protected by g_lightMutex.
std::mutex                       g_lightMutex;
std::optional<AppliedLightState> gAppliedLight;
std::optional<AppliedLightState> gTrailingLight;
std::optional<uchar>             gPumpkinBrightness;

// ---------- helpers (all bedrock calls go through bedrock::g_syms) ----------
using bedrock::g_syms;

[[nodiscard]] uchar clampBrightness(uchar v) { return v > 15 ? 15 : v; }

[[nodiscard]] uchar getBlockBrightness(Block const& block) {
    if (!g_syms.Block_getLightEmission) return 0;
    return clampBrightness(g_syms.Block_getLightEmission(&block));
}

[[nodiscard]] uchar getPumpkinBrightness(BlockTypeRegistry const& reg) {
    if (gPumpkinBrightness.has_value()) return *gPumpkinBrightness;
    if (!g_syms.BlockTypeRegistry_getDefault) return 0;

    bedrock::ScopedHashedString hs{std::string{kPumpkinBlockName}.c_str()};
    auto const& blk = g_syms.BlockTypeRegistry_getDefault(&reg, hs.ref(), false);
    gPumpkinBrightness = getBlockBrightness(blk);
    return *gPumpkinBrightness;
}

[[nodiscard]] std::optional<LightCandidate> getBlockItemCandidate(ItemStack const& stack, int priority) {
    if (!g_syms.ItemStack_isNull || g_syms.ItemStack_isNull(&stack)) return std::nullopt;
    if (!g_syms.ItemStack_isBlock || !g_syms.ItemStack_isBlock(&stack)) return std::nullopt;
    if (!g_syms.ItemStack_getBlockForRender) return std::nullopt;

    auto const* block = g_syms.ItemStack_getBlockForRender(&stack);
    if (!block) return std::nullopt;

    auto const b = getBlockBrightness(*block);
    if (b == 0) return std::nullopt;
    if (!g_syms.Block_getTypeName) return std::nullopt;

    return LightCandidate{ b, g_syms.Block_getTypeName(block), priority };
}

[[nodiscard]] std::optional<LightCandidate> getFallbackCandidate(
    ItemStack const& stack,
    BlockTypeRegistry const& reg,
    int priority,
    bool helmetMode
) {
    if (!g_syms.ItemStack_isNull || g_syms.ItemStack_isNull(&stack)) return std::nullopt;
    if (!g_syms.ItemStack_getItem) return std::nullopt;

    auto const* item = g_syms.ItemStack_getItem(&stack);
    if (!item || !g_syms.Item_getFullName) return std::nullopt;

    std::string const& full = g_syms.Item_getFullName(item);
    if ((!helmetMode && full == kShieldItemName) ||
        ( helmetMode && full == kMiningHelmetItemName)) {
        return LightCandidate{ getPumpkinBrightness(reg), std::string{kPumpkinBlockName}, priority };
    }
    return std::nullopt;
}

[[nodiscard]] LightCandidate chooseLightCandidate(LocalPlayer* player) {
    LightCandidate best{};
    if (!player) return best;

    auto* lvl = reinterpret_cast<Level*>(&g_syms.Actor_getLevel(reinterpret_cast<Actor*>(player)));
    auto* reg = g_syms.Level_getBlockTypeRegistry(reinterpret_cast<ILevel*>(lvl));
    if (!reg) return best;

    auto& inv         = g_syms.Player_getInventory(reinterpret_cast<Player*>(player));
    int   selSlot     = g_syms.Player_getSelectedItemSlot(reinterpret_cast<Player const*>(player));
    auto& mainHand    = g_syms.Inventory_getItem(&inv, selSlot);
    auto& offhand     = g_syms.Player_getOffhandSlot(reinterpret_cast<Player const*>(player));
    auto& head        = g_syms.Player_getArmor(reinterpret_cast<Actor const*>(player), ArmorSlot::Head);

    auto take = [&best](std::optional<LightCandidate> c) {
        if (!c.has_value()) return;
        if (!best.isActive() ||
            c->brightness > best.brightness ||
            (c->brightness == best.brightness && c->priority < best.priority)) {
            best = std::move(*c);
        }
    };

    take(getBlockItemCandidate(mainHand, 0));
    take(getBlockItemCandidate(offhand,  1));
    take(getFallbackCandidate (offhand, *reg, 1, false));
    take(getFallbackCandidate (head,    *reg, 2, true));

    return best;
}

[[nodiscard]] bool isSameLight(
    AppliedLightState const& applied,
    Dimension const& dim, BlockPos const& pos, std::string_view name
) {
    return applied.isActive()
        && applied.dimension == &dim
        && applied.position  == pos
        && applied.fakeBlockName == name;
}

[[nodiscard]] bool isAdjacentBlock(BlockPos const& a, BlockPos const& b) {
    return (std::abs(a.x - b.x) + std::abs(a.y - b.y) + std::abs(a.z - b.z)) == 1;
}

[[nodiscard]] float distanceToBlockCenterXZ(Vec3 const& p, BlockPos const& b) {
    float cx = float(b.x) + 0.5F;
    float cz = float(b.z) + 0.5F;
    float dx = p.x - cx;
    float dz = p.z - cz;
    return std::sqrt(dx*dx + dz*dz);
}

[[nodiscard]] bool invokeLightingCallbacks(
    BlockSource const& bs,
    BlockPos const& pos,
    std::string_view fakeBlockName,
    BlockTypeRegistry const& reg,
    bool applyFakeLight
) {
    if (!g_syms.BlockSource_getChunkAt ||
        !g_syms.LevelChunk_isReadOnly  ||
        !g_syms.LevelChunk_lightingCallbacks ||
        !g_syms.BlockTypeRegistry_getDefault ||
        !g_syms.BlockSource_getBlock ||
        !g_syms.BlockSource_getMinHeight) return false;

    auto* chunk = g_syms.BlockSource_getChunkAt(&bs, pos);
    if (!chunk || g_syms.LevelChunk_isReadOnly(chunk)) return false;

    bedrock::ScopedHashedString hs{std::string{fakeBlockName}.c_str()};
    auto const& fakeBlock = g_syms.BlockTypeRegistry_getDefault(&reg, hs.ref(), false);

    auto const& actualBlock = g_syms.BlockSource_getBlock(&bs, pos);
    int minHeight = g_syms.BlockSource_getMinHeight(&bs);

    ChunkBlockPos local{
        static_cast<int16_t>(pos.x & 15),
        static_cast<uint16_t>(pos.y - minHeight),
        static_cast<int16_t>(pos.z & 15),
    };

    if (applyFakeLight) {
        g_syms.LevelChunk_lightingCallbacks(chunk, local, actualBlock, fakeBlock,
                                            const_cast<BlockSource*>(&bs));
    } else {
        g_syms.LevelChunk_lightingCallbacks(chunk, local, fakeBlock, actualBlock,
                                            const_cast<BlockSource*>(&bs));
    }
    return true;
}

void clearOneLight(std::optional<AppliedLightState>& state) {
    if (!state.has_value() || !state->isActive()) { state.reset(); return; }

    auto& a = *state;
    auto& bs = g_syms.Dimension_getBlockSourceMain(a.dimension);
    auto* reg = g_syms.Level_getBlockTypeRegistry(a.level);
    if (reg) {
        invokeLightingCallbacks(bs, a.position, a.fakeBlockName, *reg, false);
    }
    state.reset();
}

void clearAppliedLight_locked() {
    clearOneLight(gAppliedLight);
    clearOneLight(gTrailingLight);
}

void updateTrailingLight_locked(LocalPlayer* player, LightCandidate const& cand) {
    if (!gTrailingLight.has_value()) return;
    if (!gAppliedLight.has_value() || !cand.isActive()) { clearOneLight(gTrailingLight); return; }

    auto const& t = *gTrailingLight;
    if (!t.isActive() || t.fakeBlockName != cand.fakeBlockName) { clearOneLight(gTrailingLight); return; }
    if (!isAdjacentBlock(t.position, gAppliedLight->position))   { clearOneLight(gTrailingLight); return; }

    Vec3 const& playerPos = g_syms.Actor_getPosition(reinterpret_cast<Actor const*>(player));
    if (distanceToBlockCenterXZ(playerPos, t.position) > kTrailingLightKeepDistance) {
        clearOneLight(gTrailingLight);
    }
}

void updateAppliedLight_locked(LocalPlayer* player) {
    auto cand   = chooseLightCandidate(player);
    auto* dim   = &g_syms.Actor_getDimension(reinterpret_cast<Actor const*>(player));
    auto* lvl   = reinterpret_cast<ILevel*>(&g_syms.Actor_getLevel(reinterpret_cast<Actor const*>(player)));
    Vec3 const& ppos = g_syms.Actor_getPosition(reinterpret_cast<Actor const*>(player));
    BlockPos const pos = BlockPos::fromVec3(ppos);
    auto const& bs  = g_syms.Actor_getDimensionBlockSource(reinterpret_cast<Actor const*>(player));
    auto* reg = g_syms.Level_getBlockTypeRegistry(lvl);
    if (!reg) return;

    auto* chunk = g_syms.BlockSource_getChunkAt(&bs, pos);
    if (!chunk || g_syms.LevelChunk_isReadOnly(chunk)) {
        clearAppliedLight_locked();
        return;
    }

    auto const& actualBlock = g_syms.BlockSource_getBlock(&bs, pos);
    uchar const actualBrightness = getBlockBrightness(actualBlock);

    if (gAppliedLight.has_value()) {
        auto const& applied = *gAppliedLight;
        bool sameMain = cand.isActive() && isSameLight(applied, *dim, pos, cand.fakeBlockName);
        if (!sameMain || cand.brightness <= actualBrightness) {
            if (cand.isActive() && cand.brightness > actualBrightness
                && applied.isActive()
                && applied.dimension == dim
                && applied.level     == lvl
                && applied.fakeBlockName == cand.fakeBlockName
                && isAdjacentBlock(applied.position, pos)) {
                clearOneLight(gTrailingLight);
                gTrailingLight = applied;
                gAppliedLight.reset();
            } else {
                clearOneLight(gAppliedLight);
                clearOneLight(gTrailingLight);
            }
        }
    }

    if (!cand.isActive() || cand.brightness <= actualBrightness || gAppliedLight.has_value()) {
        updateTrailingLight_locked(player, cand);
        return;
    }

    if (!invokeLightingCallbacks(bs, pos, cand.fakeBlockName, *reg, true)) {
        return;
    }

    gAppliedLight = AppliedLightState{
        .dimension     = dim,
        .level         = lvl,
        .position      = pos,
        .fakeBlockName = cand.fakeBlockName,
        .brightness    = cand.brightness,
    };

    updateTrailingLight_locked(player, cand);
}

} // namespace

// ----- public API -----

DynamicLight& DynamicLight::getInstance() {
    static DynamicLight inst;
    return inst;
}

bool DynamicLight::load() {
    LDL_LOGI("DynamicLight::load");
    return true;
}

bool DynamicLight::enable() {
    LDL_LOGI("DynamicLight::enable");
    mEnabled = true;
    return true;
}

bool DynamicLight::disable() {
    LDL_LOGI("DynamicLight::disable");
    mEnabled = false;
    std::lock_guard<std::mutex> lk(g_lightMutex);
    clearAppliedLight_locked();
    return true;
}

bool DynamicLight::unload() {
    LDL_LOGI("DynamicLight::unload");
    return disable();
}

void DynamicLight::onLocalPlayerTick(LocalPlayer* player) {
    if (!mEnabled || !player) return;
    if (!bedrock::g_syms.ok()) return;

    std::lock_guard<std::mutex> lk(g_lightMutex);
    updateAppliedLight_locked(player);
}

} // namespace mod
