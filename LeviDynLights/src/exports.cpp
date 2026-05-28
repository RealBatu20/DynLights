#include "DynamicLight.h"
#include "HookManager.h"
#include "BedrockSymbols.h"
#include "Logger.h"

#include <atomic>
#include <jni.h>

namespace {
    std::atomic<bool> g_initialized{false};
}

// ===== Required Levi Launchroid exports =====
extern "C" __attribute__((visibility("default")))
void mod_on_load(void* /*userdata*/) {
    if (g_initialized.exchange(true)) return;
    LDL_LOGI("mod_on_load");

    if (!bedrock::resolveAll()) {
        LDL_LOGE("Symbol resolution failed. DynLights inactive.");
        return;
    }
    if (!hooks::installAll()) {
        LDL_LOGE("Hook installation failed.");
        return;
    }
    mod::DynamicLight::getInstance().load();
    mod::DynamicLight::getInstance().enable();
    LDL_LOGI("LeviDynLights initialised.");
}

extern "C" __attribute__((visibility("default")))
void mod_on_unload() {
    if (!g_initialized.exchange(false)) return;
    LDL_LOGI("mod_on_unload");
    mod::DynamicLight::getInstance().disable();
    mod::DynamicLight::getInstance().unload();
    hooks::removeAll();
    bedrock::unloadLib();
}

extern "C" __attribute__((visibility("default")))
void mod_on_tick(float /*dt*/) {
    // DynamicLights drives itself from the hooked LocalPlayer::tickWorld,
    // so per-frame ticking is a no-op. Kept for ABI compliance.
}

extern "C" __attribute__((visibility("default")))
void mod_draw_frame() {
    // No overlay. Hook into ImGui from a sibling mod if you want UI.
}

// ===== Optional JNI bridge =====
extern "C" __attribute__((visibility("default")))
JNIEXPORT void JNICALL
Java_com_example_modmenu_MainActivity_DrawMenu(JNIEnv* /*env*/, jobject /*thiz*/) {
    // No-op for this mod. Provided for ABI compliance with your menu host.
}

extern "C" __attribute__((visibility("default")))
JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* /*vm*/, void* /*reserved*/) {
    LDL_LOGI("JNI_OnLoad (libDynLights.so)");
    return JNI_VERSION_1_6;
}

// Convenience toggle from Java/loader:
//   System.loadLibrary("DynLights");
//   long h = dlsym(RTLD_DEFAULT, "ldl_set_enabled"); ((void(*)(int))h)(0);
extern "C" __attribute__((visibility("default")))
void ldl_set_enabled(int enabled) {
    mod::DynamicLight::getInstance().setEnabled(enabled != 0);
    LDL_LOGI("ldl_set_enabled(%d)", enabled);
}

extern "C" __attribute__((visibility("default")))
int ldl_is_enabled() {
    return mod::DynamicLight::getInstance().isEnabled() ? 1 : 0;
}
