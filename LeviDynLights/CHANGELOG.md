# Changelog

## 1.0.0 — initial Android port
- Ported dreamguxiang/DynamicLights from LeviLamina (Windows/xmake) to
  Levi Launchroid (Android/CMake/NDK).
- Replaced `LL_TYPE_INSTANCE_HOOK` with Dobby inline hooks.
- Replaced LeviLamina logger with `__android_log_print`.
- Replaced LeviLamina symbol resolver with `dlsym` against `libminecraftpe.so`.
- Added thread-safe state, runtime toggle, JNI bridge.
- Output: `build/libDynLights.so`.
