# Credits and sources

Thanks to **floh-bhaptics** for [Titanfall2VR_bhaptics 1.7.2](https://github.com/floh-bhaptics/Titanfall2VR_bhaptics/tree/d95f148d3d8ab193a2d9f6efc248db0eba53ed66). Its game events and effect names inspired TrueGear Support. The standalone addon uses its own game scripts and connects directly to TrueGear Player.

- [Respawn Entertainment and Electronic Arts](https://www.ea.com/games/titanfall/titanfall-2) created Titanfall 2.
- [CircuitLord and the Titanfall 2 VR team](https://github.com/CircuitLord/CircuitLordVRModInstaller) made the VR mod and installer. The addon reads the weapon hand and VR interaction counters. The launcher extends the [v4 catalog](https://github.com/CircuitLord/CircuitLordVRModInstaller/blob/main/manifest-v4.json) locally.
- [nicotrial’s SimHub addon](https://github.com/nicotrial/Titanfall2-SimHub-Motion-Addon) inspired the original Titan footstep and shoulder rocket detection.
- The [original credits](https://github.com/floh-bhaptics/Titanfall2VR_bhaptics/blob/d95f148d3d8ab193a2d9f6efc248db0eba53ed66/README.md#credits) also acknowledge [PurplePeanut00](https://github.com/PurplePeanut00/titanfall2-vr-provolver) and [Astienth](https://github.com/Astienth/GunmanContracts_Provolver) for ProTube support. The standalone version does not include ProTube.

## Interfaces and references

- [R2Northstar](https://github.com/R2Northstar/NorthstarLauncher/tree/afe0bce75d54cfc0eb8ac6aed03098aae488a360/primedev) publishes the [plugin interfaces](https://github.com/R2Northstar/NorthstarLauncher/tree/afe0bce75d54cfc0eb8ac6aed03098aae488a360/primedev/plugins/interfaces), [Squirrel bindings](https://github.com/R2Northstar/NorthstarLauncher/blob/afe0bce75d54cfc0eb8ac6aed03098aae488a360/primedev/squirrel/squirrel.cpp) and [mod examples](https://github.com/R2Northstar/NorthstarMods). See the [Northstar MIT license](Northstar-LICENSE.txt).
- The [TrueGear SDK](https://truegear.cn/sdk) and [vr-commiter’s connection guide](https://github.com/vr-commiter/How-to-connect-the-TrueGear-suit) document the Player protocol. This addon sends vibration patterns over [WinHTTP WebSockets](https://learn.microsoft.com/windows/win32/api/winhttp/nf-winhttp-winhttpwebsocketsend).
- [GeneralEffect](https://github.com/vr-commiter/GeneralEffect/tree/3fce38a614f6f565c74383fa261eb0486390a820) and the [TrueGear motor map](https://static.truegear.cn/bbs/dev/image3.png) guided motor placement. The named hand effects establish the wearer’s left and right. The [bHaptics motor map](https://docs.bhaptics.com/de/sdk/further/motor) was used for comparison.
- [Khronos OpenXR headers](https://github.com/KhronosGroup/OpenXR-SDK/tree/e5df31de6c15b4900aee3092273194e51282000d) define the controller layer interface. Tests use the [OpenXR loader](https://github.com/KhronosGroup/OpenXR-SDK-Source) with a simulated runtime.

## Standalone version

TrueGear Support includes its own Northstar adapter, two game scripts, a TrueGear Player adapter and [62 vest effects](PATTERNS.md). OpenXR Vibrations forwards controller feedback by default through the launcher. The addon suppresses duplicate effects.

Thanks to the players who tested recoil, hand placement and jumps. Their feedback helped tune the strength and move the jump effect to the back.

Build and test tools include [LLVM-MinGW](https://github.com/mstorsjo/llvm-mingw), [GCC](https://gcc.gnu.org/), [Python](https://www.python.org/), [PowerShell](https://github.com/PowerShell/PowerShell) and [Squirrel](https://github.com/albertodemichelis/squirrel/tree/v3.2).

This is an independent community project. The original addon revision linked above has no general license file. These credits do not grant rights to redistribute third-party code or assets.

## Event comparison

[vr-commiter/Titanfall2](https://github.com/vr-commiter/Titanfall2) served as a reference for the Player registration protocol and available movement and Titan events. The additional vibration patterns are original to this addon.

## 0.2.10 integration

The seven-overlay generator, VPK reader adapter and adapted shield handling are from [vr-commiter/Titanfall2](https://github.com/vr-commiter/Titanfall2/tree/50e61401bc894578235d93dda4ddd88fff01392e), used under [MIT](TrueGear-LICENSE.txt). [nlohmann/json](JSON-LICENSE.txt) parses the local configuration. See [provenance](INTEGRATION.md).
