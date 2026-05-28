#pragma once
#include "BedrockTypes.h"

namespace mod {

class DynamicLight {
public:
    static DynamicLight& getInstance();

    bool load();
    bool enable();
    bool disable();
    bool unload();

    // Called by HookManager from the hooked LocalPlayer::tickWorld
    void onLocalPlayerTick(LocalPlayer* player);

    bool isEnabled() const noexcept { return mEnabled; }
    void setEnabled(bool on) noexcept { mEnabled = on; }

private:
    DynamicLight() = default;
    bool mEnabled = true;
};

} // namespace mod
