#include "Logger.h"
#include <cstdlib>

extern "C" void mod_on_load(void*);
extern "C" void mod_on_unload();

__attribute__((constructor))
static void ldl_ctor() {
    LDL_LOGI("libDynLights.so loaded (ctor).");
    // Levi Launchroid normally calls mod_on_load explicitly; but if it
    // simply dlopen()s us, this constructor will auto-init.
    if (std::getenv("LDL_AUTOINIT") != nullptr) {
        mod_on_load(nullptr);
    }
}

__attribute__((destructor))
static void ldl_dtor() {
    LDL_LOGI("libDynLights.so unloaded (dtor).");
}
