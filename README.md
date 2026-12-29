# TrueGear Support

TrueGear vest support for [CircuitLord’s Titanfall 2 VR mod](https://github.com/CircuitLord/CircuitLordVRModInstaller) with 62 game effects and optional **Quest controller feedback**.

## Requirements

- Titanfall 2 VR installed through CircuitLord on Windows 64-bit.
- [TrueGear Player](https://truegear.cn/) installed and running, with your TrueGear devices connected.

Vibration only.

## Installation

### Addon only

Close the game and extract [Titanfall2VR_truegear.zip](https://github.com/Slinghorse-Ship/Titanfall2VR_TrueGearSupport/releases/download/v0.2.5/Titanfall2VR_truegear.zip) into your Titanfall 2 `TF2VR` folder. Merge the `mods` and `plugins` folders. Launch in VR through CircuitLord. The addon works without PowerShell.

### Optional launcher for Quest controller feedback

The official CircuitLord catalog does not yet include TrueGear Support. This launcher adds it locally and enables controller feedback. Only the launcher requires [PowerShell 7](https://aka.ms/powershell) or Windows PowerShell with permission to run local scripts.

1. Close the game and CircuitLord. Extract [TrueGear-Support.zip](https://github.com/Slinghorse-Ship/Titanfall2VR_TrueGearSupport/releases/download/v0.2.5/TrueGear-Support.zip) outside the game folder.
2. Run `Start-TrueGear.cmd` and select **Titanfall 2 VR → Addons → TrueGear Support → Install**.
3. Close CircuitLord. Run `Start-TrueGear.cmd` again and select **Launch in VR**.

Use this launcher each time you play for controller feedback.

### How Quest controller vibrations work

Your Quest controllers still vibrate normally. The launcher also turns in-game OpenXR vibration requests into short vest pulses. A left-hand vibration uses two motors on the left abdomen and two on the left back. The right hand mirrors this. Both hands together, or a request with no hand specified, use all eight motors.

The pulse follows the requested strength and duration within a range of 14–75% and 55–110 ms. A nearby game effect takes priority to avoid double pulses. Menu vibrations can also reach the vest.

## What you’ll feel

- Recoil starts on your chest and back together on the firing side. Automatic fire gives short taps. Sniper rifles give a longer pulse and shotguns give the strongest kick.
- Three distinct reload pulses as you remove the magazine, insert a new one and rack the weapon.
- A growing rumble as you charge the Charge Rifle or Plasma Railgun.
- Heavy Titan footsteps, shoulder rockets, shields and core abilities.
- A lift through your abdomen and back when you jump, a thump at your hips when you land and hits from the direction of incoming fire.
- A sweep from your lower abdomen around both hips to your lower back as you start a slide.
- A wave across all 40 vest motors, rising from waist to shoulders on death and sweeping downward on a fatal fall.

[All 62 effects](PATTERNS.md) · Some effects are campaign-only.

## Credits

Thanks to **floh-bhaptics** for the [original addon](https://github.com/floh-bhaptics/Titanfall2VR_bhaptics), **CircuitLord** for Titanfall 2 VR and **nicotrial** for the Titan footstep and rocket detection techniques.

[Full credits and sources](CREDITS.md)
