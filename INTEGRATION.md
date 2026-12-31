# Integration notes for maintainers

This is an independent integration for Steam 1237970 with one native Player connection. The [reference project](https://github.com/vr-commiter/Titanfall2/tree/50e61401bc894578235d93dda4ddd88fff01392e) targets a different VR DLL. This port uses its MIT overlay generator and adapts its confirmed shield callbacks to TG_Play. The package does not depend on the 1.0.17 native hand-state layout. No original game or VR scripts are stored in the repository. Generate all seven overlays locally. Their original licenses and redistribution conditions still apply.

## Signals

- SERVER and single-player callbacks distinguish enemy contacts on the Gun Shield, Heat Shield, Particle Wall, Sword Block and Vortex Shield. The reflection path checks that rounds were fired back. The existing deployment cues remain separate.
- A positive draw ticket identifies a body draw. Slot 1 is the left hip and slot 3 the right hip. Slot 0 compares the tracked hand with estimated shoulder anchors. Ambiguous positions use the combined shoulder cue. A transition to empty hands close to the matching slot suggests storage. A world pickup uses its own acknowledgement and the reported weapon hand. The scripted Eye Case supplies an explicit grab side.
- A support hand near a shoulder with a removed magazine is a candidate for ammunition. The same weapon must gain rounds within 2.5 seconds. The cue can be delayed until insertion. Empty grabs, weapon changes and interrupted tracking clear the candidate. This is an inference. Hand transfers, secondary grips and all physical releases are not directly observable. Existing grenade take and store cues cover the chest slot.
- Some server actions are unavailable after restoring old saves until a new map initializes. The legacy client fallback remains available. The port does not assert parity for every internal diagnostic event.
- The routing table includes all 114 built-in effects. Edit while stopped and restart. Use enabled, gain_percent (0–100), cooldown_ms (0–60000) and uuid (another key of the same death and full-strength class). Zero mutes, nonzero levels have a floor of 14. Missing routes are silent. Configuration failure disables playback. No electrical stimulation.

## Validation

Run `python tests/events_210.py PATH_TO_SQUIRREL_3_2` for the additional 22 synthetic triggers and negative cases. The native route test renders 114 keys at eight angles and five heights. The simulator cannot check the Respawn compiler, wearing comfort or real callback timing. Test a new campaign map, a restored checkpoint, a cross-body draw, an empty pouch and a hostile shield impact before a public release. Keep the VR mod and Northstar originals intact.

The seven source hashes are in `sources.json`. The generator validates the VPK index, extracted entries, extractor hash, source anchors and generated files. The reviewed tool must be built from LF sources. Original generator and shield logic are covered by TrueGear-LICENSE.txt. Northstar and nlohmann/json notices accompany the runtime.
