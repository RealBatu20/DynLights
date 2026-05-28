# DynLights

# LeviDynLights 🔦

A native Android (`.so`) port of the **DynamicLights** LeviLamina mod
[(dreamguxiang/DynamicLights)](https://github.com/dreamguxiang/DynamicLights)
for **Levi Launchroid** running Minecraft: Bedrock Edition on Android.

Holding a light-emitting block, a `minecraft:shield` (offhand), or a
`minecraft:golden_helmet` (head) makes the world around the player light up —
without ever placing a real block. The mod intercepts
`LocalPlayer::tickWorld` and feeds the chunk's lighting callbacks a fake
"current block" so the engine recomputes light at the player's position
and an adjacent trailing position for smooth transitions.

## 🎮 Features

- ✅ Mainhand block → light source (e.g. torch, glowstone, sea lantern, jack-o-lantern)
- ✅ Offhand block → light source (priority just below mainhand)
- ✅ Offhand shield → lit-pumpkin-strength fallback
- ✅ Head slot golden helmet → "mining helmet" lit-pumpkin fallback
- ✅ Trailing light at the previous adjacent block
- ✅ Thread-safe (`std::mutex` around all lighting state)
- ✅ Crash-resilient (every Bedrock call null-checked + try/catch in tick)
- ✅ Runtime symbol resolution from `libminecraftpe.so` via `dlsym`
- ✅ Dobby inline-hooked `LocalPlayer::tickWorld`
- ✅ JNI bridge + `ldl_set_enabled()` / `ldl_is_enabled()` toggle exports

## 🧱 ABI

| Property            | Value                |
|---------------------|----------------------|
| ABI                 | `arm64-v8a`          |
| Android API         | 21                   |
| Renderer            | OpenGL ES 3.0 (linked, unused)|
| NDK                 | r26d                 |
| Build type          | Release              |
| Output              | `build/libDynLights.so` |

## 🛠️ Building (Termux)

```bash
pkg install -y clang cmake ninja make wget unzip git python
git clone <this repo> LeviDynLights
cd LeviDynLights
chmod +x build.sh
./build.sh
```

The script will:
1. Install needed Termux packages.
2. Download Android NDK r26d to `$HOME/android-ndk-r26d` (if missing).
3. Clone [jmpews/Dobby](https://github.com/jmpews/Dobby) into `external/dobby/`.
4. Configure and build with Ninja.
5. Copy the artifact to `build/libDynLights.so`.

## 📲 Installing on Levi Launchroid

1. Copy `build/libDynLights.so` into Levi Launchroid's mod folder
   (typically `/sdcard/Android/data/<launcher_pkg>/files/mods/`).
2. Enable the mod from the Levi Launchroid mod list.
3. Launch Minecraft Bedrock.
4. Hold a torch / glowstone / lit-pumpkin / shield / golden-helmet → light follows you.

`adb logcat -s LeviDynLights` to follow logs.

## 🎛️ Runtime toggle from a host loader

```cpp
void* h = dlopen("libDynLights.so", RTLD_LAZY);
auto set = (void(*)(int))dlsym(h, "ldl_set_enabled");
set(0); // disable
set(1); // enable
```

From Java:

```java
System.loadLibrary("DynLights"); // loads libDynLights.so
```

## 🔁 Required exports

```cpp
extern "C" void mod_on_load(void* userdata);
extern "C" void mod_on_unload();
extern "C" void mod_on_tick(float dt);
extern "C" void mod_draw_frame();

JNIEXPORT void JNICALL
Java_com_example_modmenu_MainActivity_DrawMenu(JNIEnv*, jobject);
```

## 🩹 Renaming the output

To change `libDynLights.so` → `libYourName.so`, edit `CMakeLists.txt`:

```cmake
set_target_properties(DynLights PROPERTIES OUTPUT_NAME "YourName")
```

## 🐛 Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| `dlopen(libminecraftpe.so) failed` | Mod ran outside the MCBE process | Make sure Levi Launchroid injects the `.so` into MCBE, not a wrapper process. |
| `Missing symbol: _ZN11LocalPlayer9tickWorldERK4Tick` | MCBE version changed mangling | Open the `.so` in Ghidra/IDA, find `LocalPlayer::tickWorld`, copy its mangled name, replace it in `BedrockSymbols.cpp`. Or convert that entry to a pattern scan. |
| `DobbyHook ... failed rc=-1` | Target page not executable / Dobby cache | Ensure `external/dobby` was built; check `adb logcat` for SELinux denials. |
| No light visible | All symbols resolved? | `adb logcat -s LeviDynLights` and look for "Symbol resolve: N ok, M missing". M must be 0. |
| Crashes on world exit | Lighting state held a dangling dimension ptr | Already mitigated by `mod_on_unload` → `clearAppliedLight`. Confirm Levi Launchroid actually calls `mod_on_unload` on world close. |

## 📚 References / used URLs

- https://github.com/dreamguxiang/DynamicLights  (original LeviLamina mod)
- https://github.com/ocornut/imgui?tab=readme-ov-file#usage
- https://github.com/ocornut/imgui/tree/master/examples
- https://github.com/ocornut/imgui/wiki/Getting-Started
- https://github.com/ocornut/imgui/wiki/Useful-Extensions
- https://github.com/OpenMCBE/Display-FPS/blob/main/src/main.cpp
- https://github.com/MrTusarRX/imGui-Easy
- https://github.com/jmpews/Dobby  (inline hooking)
- https://github.com/LiteLDev/LeviLamina  (parent ecosystem)

## 📜 License

Mirrors the upstream license (CC0-1.0). See `LICENSE`.
