# Packaging TrueGear Support

Download [TrueGear-Support.zip](https://github.com/Slinghorse-Ship/Titanfall2VR_TrueGearSupport/releases/latest/download/TrueGear-Support.zip) from the latest release. The starter adds TrueGear to CircuitLord locally. GitHub’s **Download ZIP** gives you the source code. If you already have the launcher kit, follow the [installation steps](README.md#installation).

## Build with reviewed game inputs

Use Python 3.10+, LLVM-MinGW x64 and a local game installation. Build [the pinned VPK reader](mod/tools/vendor/SOURCES.md) with LF line endings and Go 1.24.0 on Windows. Run `python integrate.py GAME_ROOT PATH_TO_TF2_VPK2TAR` on Windows. This checks seven sources and stages their local overlays and the pinned JSON header under build. For a shell build use `sh build.sh GAME_ROOT PATH_TO_TF2_VPK2TAR` on a Windows environment with the indicated tools. The plugin needs `-DTG_ROUTING`. See [integration notes](INTEGRATION.md).

## Packages

- `build/TrueGear-Support.zip` contains the [CircuitLord launcher](README.md#installation) and addon. The starter verifies the package, catalog and bundled OpenXR layer before opening CircuitLord. This layer is byte-identical to the one in the addon and is available before installation. Only the Titanfall VR process can bind it. The launcher includes a snapshot of the official v4 catalog taken at build time. For an offline build, pass the DLL path and an existing manifest as the first and second arguments of `package.py`.
- `build/TrueGear/Titanfall2VR_truegear.zip` contains the `mods` and `plugins` folders CircuitLord extracts into `TF2VR`. Keep this archive intact for the catalog.

## CircuitLord submission

The catalog belongs to [CircuitLord](https://github.com/CircuitLord/CircuitLordVRModInstaller). Keep the addon ZIP separate from the launcher kit. Use the exact release asset to prepare a patch against a fresh copy of the official `manifest-v4.json`.

```sh
python3 installer/catalog_patch.py /path/to/manifest-v4.json build/TrueGear/Titanfall2VR_truegear.zip build/truegear.patch
```

This only writes a proposed diff. Before submitting it, publish the reviewed ZIP as `Titanfall2VR_truegear.zip` on the matching `v<version>` release of this repository. Download that asset and rerun the command with the downloaded file. Only submit if the patches match and testing on the target hardware has passed. Use a fresh output filename for each run. The installer will list TrueGear by default once the maintainer accepts and ships the catalog entry.

The catalog entry handles installation and updates. Controller forwarding also needs the OpenXR layer at launch. On Windows, the starter sets `XR_API_LAYER_PATH` and `XR_ENABLE_API_LAYERS` for the process it starts. To support direct launch from the standard installer, [CircuitLord’s VR command](https://github.com/CircuitLord/CircuitLordVRModInstaller/blob/main/src/titanfall.rs) would need to enable the verified layer for Titanfall 2 VR when this addon is installed. No system-wide layer registration is required.

## Tests

The [coverage matrix](tests/COVERAGE.md) lists the simulated game action, play modes, front and back motor counts, timing and intended feel for every cue. Run the tests from the project root. The matrix stays outside both user packages.

Use g++, the OpenXR loader and [Squirrel 3.2](https://github.com/albertodemichelis/squirrel/tree/v3.2).

```sh
SQ=/path/to/sq sh verify.sh
python3 tests/package_check.py
python3 tests/profile.py
```

On Windows, run `python tests/launcher.py` with GCC on your PATH. The test extracts the kit into a temporary directory and runs the packaged CMD with a mock installer. Use `Start-TrueGear.cmd -Check` to print the launch settings without starting CircuitLord. The tests use simulated game frames, a fake Player, a test OpenXR runtime and a mock installer. They cannot verify the game’s script compiler or how the vest feels. Check the version-specific Northstar bindings after game updates.

## Reading the log

Each line starts with milliseconds since plugin startup. The log rotates at about 8 MiB or on restart. The previous file is `previous.log` beside `session.log`. Set `TRUEGEAR_TRACE=0` before launch to keep only the header and warnings.

| Entry | Meaning |
| --- | --- |
| `vm_bound`, `client_start`, `campaign_start` | Native functions registered and scripts started |
| `xr_bound active=1`, `xr` | Controller layer attached and vibration observed. Hand masks are 1 for left, 2 for right and 3 for both or unspecified |
| `xr_setting enabled=0` or `1` | The client disabled or enabled controller forwarding when gameplay started or resumed. The log records state changes, not individual menu clicks. |
| `probe`, `event` | Observed game state and the named effect it triggered |
| `drop`, `stop`, `disconnect`, `trace_overflow` | Skipped events, queue resets, connection loss or missing log lines |
| `Shake sent` | A message reached the local socket. The vest does not confirm playback here |

The report highlights events within 200 ms of controller feedback. Timing alone cannot establish what triggered a pulse. If the log is missing, check `TF2VR/logs` for plugin or script errors.

## Timing

Death and fatal falls use five consecutive 40 ms Shake tracks, one per row with four front and four back motors. Other effects use up to three tracks. Each effect is sent in one message to `ws://127.0.0.1:18233/v1/tact/`. A pattern lasts at most 200 ms. The queue holds 32 game events and discards requests older than 100 ms. A reset clears pending requests. Pulses already sent can finish.

OpenXR Vibrations combines left (8, 12, 108, 112) and right (11, 15, 111, 115) requests using the highest amplitude and longest duration. Stops remove the affected hand from pending feedback. Each game effect cancels pending feedback and suppresses new requests for at least 95 ms or the full effect duration, whichever is longer.

For 500 ms after a game effect, hands merge for 30 ms, pulses last 55–110 ms and the cooldown is 180 ms. Otherwise, hands merge for 5 ms so a stop on the next frame can follow a short pulse. Pulses last 75–110 ms with at least 100 ms between starts. The square root of the amplitude lifts low levels during these quieter periods. Both paths use 14–75% strength. This timing rule also applies in menus. The game does not label cutscenes here.

## Campaign saves

Northstar calls the server initializer on a [fresh map spawn](https://github.com/R2Northstar/NorthstarLauncher/blob/afe0bce75d54cfc0eb8ac6aed03098aae488a360/primedev/squirrel/squirrel.cpp#L556-L623). Loading a checkpoint can skip that callback even when both VMs exist. The client therefore observes the following transitions throughout single-player. It can cover a missing individual callback too.

- The same local pilot goes from alive to dead. Only a fall damage record for that pilot within 200 ms selects the fatal fall pattern. A lost view, replay or stale frame resets the observation.
- A piloted Titan dies at zero health, or the same companion Titan goes from alive to dead at zero health. Disembarking or losing sight of the Titan is insufficient.
- The same Titan loses at least 10 units of dodge power in one frame. On time-shift maps the equipped time-shift device starts charging or spends a charge. These two signals need in-game validation.
- A slide starts when the local pilot enters `IsSliding()` and touches ground. The client logs `slide start` and `slide end` and sends one `player_slide` wave per slide. Loading mid-slide sets a baseline.
- Jump and landing keep their existing movement detection. Only the server can confirm a grenade was stored or a scripted quick reset occurred without a fatal hit. The VR holster mask indicates available ammunition and cannot distinguish storage from cancellation.

The worker merges matching reports from the two VMs. The first report wins, including a shared 650 ms window for death and fatal falls. VM teardown clears all windows. Both modes reject stale death frames and check a piloted Titan loss before classifying pilot death. Only campaign mode can identify fatal falls. The addon sends no commands to the game.

Enemy footsteps use NPC stride estimates. Titan landings require ground contact after a rapid descent in a continuous local view. Nearby explosions and timeline changes are estimates. Multiple shots in one frame may register as one.

## Additional Windows checks

Link the mock worker in `verify.sh` with `-lwinmm` on Windows for millisecond timer resolution during the tests. For an optional registration check, compile `tests/registration.cpp` with C++17, `-Isrc -lwinhttp` and run it with TrueGear Player open. It connects twice on localhost, checks both registration replies and sends no effects.
