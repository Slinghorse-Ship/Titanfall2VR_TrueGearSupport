#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
// Northstar owns the Player. Only join an existing OpenXR layer after all
// plugins have initialized. Never load a layer or VR runtime from here.
#include "haptics.h"
#include "../openxr/bridge.h"

namespace {
HMODULE layer = nullptr;
TGBind bindReceiver = nullptr;

void receive(unsigned hands, float amplitude, int ms) noexcept {
    try {
        if (ms == 0) feedback::StopController(hands);
        else feedback::Controller(hands, amplitude, ms);
    } catch (...) {} // Never propagate an exception into the headset runtime.
}
}

namespace feedback {
bool BindControllerLayer() {
    if (layer) return true;
    HMODULE existing = nullptr;
    // Keep this module alive until Unbind, even if the runtime closes first.
    if (!GetModuleHandleExW(0, TGModule, &existing)) return false;
    auto attach = reinterpret_cast<TGBind>(GetProcAddress(existing, TGEntry));
    if (!attach || !attach(receive)) {
        FreeLibrary(existing);
        return false;
    }
    bindReceiver = attach;
    layer = existing;
    return true;
}

void UnbindControllerLayer() {
    if (!layer) return;
    bindReceiver(nullptr); // waits for in-flight receivers before unloading
    bindReceiver = nullptr;
    FreeLibrary(layer);
    layer = nullptr;
    StopController(3);
}
}
