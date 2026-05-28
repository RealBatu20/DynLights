#include "HookManager.h"
#include "BedrockSymbols.h"
#include "DynamicLight.h"
#include "Logger.h"

#include <dobby.h>

namespace hooks {

namespace {

using fn_tickWorld = void(*)(LocalPlayer*, Tick const&);
fn_tickWorld g_origTickWorld = nullptr;

void hookedTickWorld(LocalPlayer* self, Tick const& tick) {
    if (g_origTickWorld) {
        g_origTickWorld(self, tick);
    }
    try {
        mod::DynamicLight::getInstance().onLocalPlayerTick(self);
    } catch (...) {
        LDL_LOGE("Exception in onLocalPlayerTick swallowed.");
    }
}

bool g_installed = false;

} // namespace

bool installAll() {
    if (g_installed) return true;
    if (!bedrock::g_syms.ok()) {
        LDL_LOGE("Symbols not resolved; cannot install hooks.");
        return false;
    }

    void* target = reinterpret_cast<void*>(bedrock::g_syms.LocalPlayer_tickWorld);
    int rc = DobbyHook(
        target,
        reinterpret_cast<dobby_dummy_func_t>(&hookedTickWorld),
        reinterpret_cast<dobby_dummy_func_t*>(&g_origTickWorld)
    );

    if (rc != 0) {
        LDL_LOGE("DobbyHook(LocalPlayer::tickWorld) failed rc=%d", rc);
        return false;
    }
    g_installed = true;
    LDL_LOGI("Hooked LocalPlayer::tickWorld @ %p (orig=%p)", target, (void*)g_origTickWorld);
    return true;
}

void removeAll() {
    if (!g_installed) return;
    void* target = reinterpret_cast<void*>(bedrock::g_syms.LocalPlayer_tickWorld);
    DobbyDestroy(target);
    g_origTickWorld = nullptr;
    g_installed = false;
    LDL_LOGI("Removed all hooks.");
}

} // namespace hooks
