# Titanfall 2 VR · TrueGear 0.2.10

Single-player integration for CircuitLord VR with [TrueGear.Events](TF2VR/mods/TrueGear.Events) and [TrueGear.Native](TrueGear.Native). This edition uses game events only. There is no launcher or controller-vibration relay. The separate [CircuitLord edition](https://github.com/Slinghorse-Ship/Titanfall2VR_TrueGearSupport/tree/main) includes the optional relay.

## Player package

Use one edition at a time. Exit the game and back up your existing configuration before updating. Do not mix this build with another Titanfall TrueGear plugin. In particular Windows treats Titanfall2VR_truegear.dll and Titanfall2VR_TrueGear.dll as the same file. Disable the previous event mod before switching. Merge the packaged TF2VR directory into the game root. Run TrueGear Player, connect the vest and start VR as usual.

The ZIP contains the plugin, 114 [configurable routes](TrueGear.Native/config/titanfall2-truegear.json), campaign observers, seven locally generated overlays and license notices. Set options in `TF2VR/plugins/TrueGear/titanfall2-truegear.json`. Every effect includes a local vibration pattern. No additional effect library is needed.

## For maintainers

1. Use Windows x64, Python 3.10+, LLVM-MinGW and an installed CircuitLord 1.0.33 profile. Build [the verified reader](TF2VR/mods/TrueGear.Events/tools/vendor/SOURCES.md) from an LF checkout using Go 1.24.0.
2. Run `python build.py "PATH_TO_TITANFALL2" "PATH_TO_TF2_VPK2TAR.EXE"`. The build verifies the pinned sources and JSON header, builds the native DLL, exercises all routes and checks the contents of `build/Titanfall2VR_TrueGear.zip`. Only the maintainer needs build tools.
3. For an independent CMake build prepare inputs with `python integrate.py GAME_ROOT EXTRACTOR`, then use `cmake -S TrueGear.Native -B build/native -A x64`, `cmake --build build/native --config Release` and `ctest --test-dir build/native -C Release`.
4. Read [integration notes and test limits](INTEGRATION.md) before distribution. The original source files and generated game overlays are excluded from Git. No live engine or vest test has been completed for this revision.

[Event catalog](TF2VR/mods/TrueGear.Events/events.json) · [92 base patterns](PATTERNS.md) · [22 new patterns](ADDITIONS.md) · [Upstream](https://github.com/vr-commiter/Titanfall2)
