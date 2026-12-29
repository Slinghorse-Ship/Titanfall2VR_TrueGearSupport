#pragma once

// Process-local, versioned C ABI between two independently loaded DLLs.
// The receiver must not call back into the layer. ms == 0 cancels a hand.
using TGReceiver = void (*)(unsigned hands, float amplitude, int ms) noexcept;
using TGBind = int (*)(TGReceiver);
inline constexpr wchar_t TGModule[] = L"TF2VR_OpenXRVibrations.dll";
inline constexpr char TGEntry[] = "TF2VR_BindHapticsV1";
