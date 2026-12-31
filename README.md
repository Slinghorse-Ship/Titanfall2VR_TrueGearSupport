# TrueGear Support for Titanfall 2 VR · 0.2.9

TrueGear vest support for [CircuitLord’s Titanfall 2 VR mod](https://github.com/CircuitLord/CircuitLordVRModInstaller). All 92 game effects work independently of controller forwarding. **OpenXR Vibrations is optional**.

## Changes in 0.2.9

- Added 30 patterns, including separate recoil for five more pilot weapon groups on each side and five Titan weapons.
- Added double jump, wall hang, phase entry and exit, melee, executions, five shield activations, shield break and recovery, the doomed state and core shutdown.
- The addon registers Titanfall 2 with TrueGear Player on each connection. In-game events remain available with OpenXR forwarding turned off.
- Shield activations indicate deployment. Individual reflected projectiles and hand-specific holster or pouch interactions have no dedicated event here.

See the [simulation results](tests/COVERAGE.md) for mode-specific coverage. Check the version on the [releases page](https://github.com/Slinghorse-Ship/Titanfall2VR_TrueGearSupport/releases) or [build this revision](DEVELOPING.md).

## Requirements

- Titanfall 2 VR installed through CircuitLord on Windows 64-bit.
- [TrueGear Player](https://truegear.cn/) installed and running, with your TrueGear devices connected.

Vibration only.

## Installation

1. Extract `TrueGear-Support.zip` into a new folder.
2. If Titanfall 2 or CircuitLord is running, close it. Run `Start-TrueGear.cmd` from the extracted folder.
3. In **Titanfall 2 VR → Addons**, find **TrueGear Support**. Select **Install** the first time or **Update** if a newer version is available. If it already says **Installed**, skip this step.

Select **Launch in VR**. Next time, open `Start-TrueGear.cmd` and go straight to **Launch in VR**.

The starter adds TrueGear to CircuitLord locally and enables OpenXR Vibrations by default, including on the first launch after an update. Use the regular CircuitLord installer to update the VR mod itself. The separate `Titanfall2VR_truegear.zip` is the addon payload for CircuitLord.

### OpenXR Vibrations

Your controllers keep their normal feedback. The addon also sends short vest pulses for OpenXR vibrations, including rumble in cutscenes. A left-hand signal uses two motors on the left abdomen and two on the left back. The right hand mirrors this. Both hands together or an unspecified hand use all eight motors.

Game effects take priority to prevent double pulses.

### How to turn off OpenXR Vibrations

Open **VR Settings** from the main menu or pause menu. At the bottom, click **OpenXR Vibrations** or press **X** on your controller until it reads **OpenXR Vibrations (Off)**. Start or resume gameplay to apply the change. Select **On** in the same place to turn it back on.

**Off** stops controller rumble from reaching the vest. Your controllers still vibrate, and the 92 game effects stay active. To disable forwarding from startup for one session, including the main menu, run `Start-TrueGear.cmd -NoControllerHaptics`.

## What you’ll feel

- Recoil starts on your chest and back together on the firing side. Automatic fire gives short taps. Sniper rifles give a longer pulse and shotguns give the strongest kick.
- Three distinct reload pulses as you remove the magazine, insert a new one and rack the weapon.
- A growing rumble as you charge the Charge Rifle or Plasma Railgun.
- Heavy Titan footsteps, shoulder rockets, shields and core abilities.
- A lift through your abdomen and back when you jump, a thump at your hips when you land and hits from the direction of incoming fire.
- A sweep from your lower abdomen around both hips to your lower back as you start a slide.
- A wave across all 40 vest motors, rising from waist to shoulders on death and sweeping downward on a fatal fall.

[All 92 effects](PATTERNS.md) · Some effects are campaign-only.

## Credits

Thanks to **floh-bhaptics** for the [original addon](https://github.com/floh-bhaptics/Titanfall2VR_bhaptics), **CircuitLord** for Titanfall 2 VR and **nicotrial** for the Titan footstep and rocket detection techniques.

[Full credits and sources](CREDITS.md)
