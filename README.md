# TrueGear Support

TrueGear vest support for [CircuitLord’s Titanfall 2 VR mod](https://github.com/CircuitLord/CircuitLordVRModInstaller) with 62 game effects and **OpenXR Vibrations**.

## Requirements

- Titanfall 2 VR installed through CircuitLord on Windows 64-bit.
- [TrueGear Player](https://truegear.cn/) installed and running, with your TrueGear devices connected.

Vibration only.

## Installation

1. Download [TrueGear-Support.zip](https://github.com/Slinghorse-Ship/Titanfall2VR_TrueGearSupport/releases/download/v0.2.8/TrueGear-Support.zip) and extract it to a new folder on a local drive.
2. If Titanfall 2 or CircuitLord is running, close it. Run `Start-TrueGear.cmd` from the extracted folder.
3. In **Titanfall 2 VR → Addons**, find **TrueGear Support**. Select **Install** the first time or **Update** if a newer version is available. If it already says **Installed**, skip this step.

Select **Launch in VR**. Next time, open `Start-TrueGear.cmd` and go straight to **Launch in VR**.

The starter adds TrueGear to CircuitLord locally and enables OpenXR Vibrations by default, including on the first launch after an update. Use the regular CircuitLord installer to update the VR mod itself. The separate `Titanfall2VR_truegear.zip` is the addon payload for CircuitLord.

### OpenXR Vibrations

Your controllers keep their normal feedback. The addon also sends short vest pulses for OpenXR vibrations, including rumble in cutscenes. A left-hand signal uses two motors on the left abdomen and two on the left back. The right hand mirrors this. Both hands together or an unspecified hand use all eight motors.

Game effects take priority to prevent double pulses.

### How to turn off OpenXR Vibrations

Open **VR Settings** from the main menu or pause menu. At the bottom, click **OpenXR Vibrations** or press **X** on your controller until it reads **OpenXR Vibrations (Off)**. Start or resume gameplay to apply the change. Select **On** in the same place to turn it back on.

**Off** stops controller rumble from reaching the vest. Your controllers still vibrate, and the 62 game effects stay active. To disable forwarding from startup for one session, including the main menu, run `Start-TrueGear.cmd -NoControllerHaptics`.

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
