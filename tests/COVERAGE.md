# Vibration coverage

Each row starts with an observed simulated action. The test sends its first sampled gain, direction and height through the native worker to a mock Player. **M** is a fresh campaign map, **C** a checkpoint without the server callback and **P** multiplayer. A dash means that the fixture has no such trigger. The measured totals are 62, 61 and 57. Campaign fixtures include a time map.

**F/B** counts distinct front and back motors. Each phase shows milliseconds and Player strength. The fixtures sample half charge, a source ahead and nearby NPCs at 100 game units. See [all motor indices at nominal gain](../PATTERNS.md). Left and right refer to the wearer. The last column gives the intended sensation.

| Event | M C P | F/B | ms @ strength | Trigger and intended feel |
| --- | --- | --- | --- | --- |
| `begin_wallrun` | M C P | 6/6 | 0–50 @ 32 → 50–100 @ 42 → 100–150 @ 32 | Wallrun starts. Lift both flanks from waist to ribs. |
| `end_wallrun` | M C P | 4/6 | 0–60 @ 42 → 60–130 @ 32 | Wallrun ends. Release the shoulders toward the belt. |
| `player_jump` | M C P | 6/8 | 0–85 @ 70 → 85–135 @ 53 | Upward impulse or jump callback. Lift from the back into the chest. |
| `player_land` | M C P | 6/6 | 0–55 @ 75 → 55–110 @ 56 | Touchdown after descent. Hit the hip corners and settle at the waist. |
| `player_slide` | M C P | 6/8 | 0–60 @ 53 → 60–120 @ 70 → 120–200 @ 53 | First grounded slide frame. Wrap around the hips once, with a 200 ms guard. |
| `player_mantle` | M C P | 6/6 | 0–50 @ 45 → 50–105 @ 45 → 105–165 @ 34 | Traversal starts. Pull from the shoulders into the abdomen. |
| `player_dodge` | M C – | 4/4 | 0–55 @ 55 → 55–110 @ 41 | Dash callback or Titan power drop. Squeeze inward from both sides. |
| `zipline` | M C P | 10/12 | 0–55 @ 42 → 70–135 @ 42 → 140–195 @ 32 | Latch on. Raise two full bands into a shoulder tug. |
| `player_spawned` | M C P | 4/0 | 0–120 @ 32 | New live view. Mark readiness with one soft chest pulse. |
| `player_enter_titan` | M C P | 8/4 | 0–55 @ 35 → 55–115 @ 53 → 120–190 @ 70 | Pilot to Titan. Close the outer frame toward the chest. |
| `player_exit_titan` | M C P | 8/4 | 0–50 @ 70 → 55–110 @ 53 → 115–180 @ 35 | Titan to pilot. Open the frame away from the chest. |
| `player_killed` | M C P | 20/20 | 0–40 @ 100 → 40–80 @ 95 → 80–120 @ 90 → 120–160 @ 85 → 160–200 @ 80 | Local death. Sweep upward across the entire vest once. |
| `falling_die` | M C – | 20/20 | 0–40 @ 60 → 40–80 @ 70 → 80–120 @ 80 → 120–160 @ 90 → 160–200 @ 100 | Confirmed fatal fall or quick reset. Sweep downward to the waist. |
| `body_hit` | M C P | 2/0 | 0–110 @ 100 | Direct pilot damage. Keep full strength on the source pair. |
| `impact` | M C P | 2/0 | 0–65 @ 65 → 75–110 @ 32 | Other damage. A weaker echo on the same pair distinguishes contact. |
| `explosion` | M C P | 4/0 | 0–90 @ 80 → 90–160 @ 40 | Blast damage or nearby projectile expiry. Spread then fade at the edges. |
| `shield_damage` | M C P | 6/0 | 0–55 @ 55 → 75–120 @ 41 | Shield loss. Collapse the front edges toward the chest. |
| `heartbeat` | M C P | 2/0 | 0–55 @ 32 → 105–150 @ 24 | Low health. Two left chest taps every 820 ms while low. |
| `healing` | M C P | 6/0 | 0–55 @ 16 → 55–115 @ 24 → 115–180 @ 32 | Health rises. Soft central lift, at most once per 1.6 s. |
| `grenade_take` | M C P | 4/0 | 0–50 @ 21 → 55–115 @ 28 | Pickup counter rises. Lift from belt to abdomen. |
| `grenade_store` | M – – | 4/0 | 0–55 @ 21 → 65–125 @ 28 | Server confirms storage. Return from abdomen to belt. |
| `grenade_throw` | M C P | 2/2 | 0–50 @ 34 → 50–110 @ 45 | Projectile counter rises. Roll over the shoulders to the front. |
| `timeshift_charge` | M C – | 0/4 | 0–55 @ 29 → 60–130 @ 38 | Device charges or spends a charge. Draw inward across the back. |
| `timeshift` | M C – | 2/4 | 0–55 @ 55 → 60–115 @ 55 → 120–180 @ 41 | Large displacement on a time map. Alternate back, front and lower back. |
| `enemy_footstep` | M C P | 4/0 | 0–105 @ 67 | Nearby enemy stride. One low directional pulse, attenuated with distance. |
| `titanfall` | M C P | 4/0 | 0–65 @ 73 → 95–160 @ 55 | Fast NPC descent and touchdown. Two low directional pulses. |
| `titan_footstep` | M C P | 2/4 | 0–65 @ 45 → 90–145 @ 22 | Moving Titan crosses a half cycle. Low rear thud, then hip echo. 220 ms guard. |
| `titan_hit` | M C P | 4/4 | 0–80 @ 85 → 80–165 @ 64 | Titan damage. Carry a broad hit from chest to back. |
| `titan_destroyed` | M C P | 6/6 | 0–65 @ 85 → 70–125 @ 64 → 135–200 @ 42 | Titan loss. Three descending bands, distinct from the full pilot wave. |
| `titan_core_ready` | M C P | 0/2 | 0–55 @ 70 → 115–175 @ 70 | Core becomes available. Two separated upper back taps. |
| `titan_core_charge` | M C P | 6/6 | 0–50 @ 17 → 50–105 @ 26 → 105–165 @ 35 | Partial core charge. Lift through the center, scaled every 200 ms. |
| `titan_core_active` | M C P | 8/8 | 0–60 @ 70 → 60–125 @ 70 → 125–195 @ 53 | Core timer starts. Open from the center toward all four corners. |
| `titan_flight` | M C P | 4/8 | 0–75 @ 65 → 75–140 @ 49 → 140–200 @ 32 | Flight Core rockets active. Rising flank sweep every 300 ms. |
| `titan_laser` | M C P | 4/2 | 0–55 @ 53 → 55–155 @ 70 → 155–200 @ 35 | Laser Core active. Focus the upper back into the chest every 240 ms. |
| `titan_melee` | M C P | 10/6 | 0–45 @ 53 → 45–105 @ 70 → 105–155 @ 53 | Melee starts. Brace the sides, push forward, settle in the center. |
| `titan_shield_start` | M C P | 10/0 | 0–60 @ 53 → 60–115 @ 70 → 115–185 @ 70 | Shield activation. Expand upward on the front panel. |
| `titan_tactical` | M C P | 2/2 | 0–45 @ 70 → 65–110 @ 70 → 135–185 @ 53 | Center offhand activation. Alternate flanks, then join them. |
| `charge_railgun` | M C P | 2/2 | 0–40 @ 35 → 40–80 @ 47 | Scoped railgun charge. Draw across both shoulders every 100 ms. |
| `recoil_titan` | M C P | 4/4 | 0–45 @ 65 → 45–100 @ 49 | Titan shot. Broad front pulse rolls onto both shoulder blades. |
| `recoil_titan_rockets` | M C P | 2/8 | 0–50 @ 80 → 70–110 @ 60 → 110–140 @ 40 | Rocket offhand. Shoulder burst, pause, descending rear tail. |
| `draw_primary_l` | M C P | 2/2 | 0–50 @ 21 → 55–115 @ 28 | Primary draw. Pull from rear flank to shoulder. |
| `draw_primary_r` | M C P | 2/2 | 0–50 @ 21 → 55–115 @ 28 | Primary draw. Pull from rear flank to shoulder. |
| `draw_secondary_l` | M C P | 3/0 | 0–45 @ 21 → 50–105 @ 28 | Secondary draw. Lift from hip to ribs. |
| `draw_secondary_r` | M C P | 3/0 | 0–45 @ 21 → 50–105 @ 28 | Secondary draw. Lift from hip to ribs. |
| `reload_magazine_out_l` | M C P | 4/3 | 0–45 @ 38 → 55–100 @ 29 → 105–150 @ 19 | Magazine released. Descend along the flank. |
| `reload_magazine_out_r` | M C P | 4/3 | 0–45 @ 38 → 55–100 @ 29 → 105–150 @ 19 | Magazine released. Descend along the flank. |
| `reload_magazine_in_l` | M C P | 4/3 | 0–45 @ 19 → 45–90 @ 29 → 105–165 @ 38 | Clip count rises. Climb the flank with a final seating tap. |
| `reload_magazine_in_r` | M C P | 4/3 | 0–45 @ 19 → 45–90 @ 29 → 105–165 @ 38 | Clip count rises. Climb the flank with a final seating tap. |
| `reload_rack_l` | M C P | 2/2 | 0–45 @ 38 → 90–145 @ 29 | Rack counter rises. Two separated shoulder taps. |
| `reload_rack_r` | M C P | 2/2 | 0–45 @ 38 → 90–145 @ 29 | Rack counter rises. Two separated shoulder taps. |
| `charge_rifle_l` | M C P | 2/2 | 0–40 @ 35 → 40–80 @ 47 | Held charge. Pull forward every 100 ms while charging. |
| `charge_rifle_r` | M C P | 2/2 | 0–40 @ 35 → 40–80 @ 47 | Held charge. Pull forward every 100 ms while charging. |
| `recoil_automatic_l` | M C P | 3/2 | 0–55 @ 72 | Automatic shot. One short tap on both panels per shot. |
| `recoil_automatic_r` | M C P | 3/2 | 0–55 @ 72 | Automatic shot. One short tap on both panels per shot. |
| `recoil_pistol_l` | M C P | 2/3 | 0–70 @ 78 → 70–105 @ 59 | Pistol shot. Narrow two-panel tap and a high rear echo. |
| `recoil_pistol_r` | M C P | 2/3 | 0–70 @ 78 → 70–105 @ 59 | Pistol shot. Narrow two-panel tap and a high rear echo. |
| `recoil_rifle_l` | M C P | 4/3 | 0–75 @ 82 → 75–115 @ 62 | Rifle shot. Wide chest and shoulder tap with a rear tail. |
| `recoil_rifle_r` | M C P | 4/3 | 0–75 @ 82 → 75–115 @ 62 | Rifle shot. Wide chest and shoulder tap with a rear tail. |
| `recoil_heavy_l` | M C P | 4/6 | 0–80 @ 86 → 80–130 @ 65 → 130–155 @ 43 | Heavy shot. Broad two-panel pulse that fades down the back. |
| `recoil_heavy_r` | M C P | 4/6 | 0–80 @ 86 → 80–130 @ 65 → 130–155 @ 43 | Heavy shot. Broad two-panel pulse that fades down the back. |
| `recoil_shotgun_l` | M C P | 6/6 | 0–90 @ 90 → 90–145 @ 68 → 145–180 @ 45 | Shotgun shot. Strongest two-panel pulse, spreading to the flank. |
| `recoil_shotgun_r` | M C P | 6/6 | 0–90 @ 90 → 90–145 @ 68 → 145–180 @ 45 | Shotgun shot. Strongest two-panel pulse, spreading to the flank. |

## Limits and evidence

- The simulator observes 62 distinct ordered motor paths in these examples even when intensity, timing, motor order within a stage and message IDs are ignored. This cannot predict how similar two effects will feel.
- A previous build received user confirmation of a working jump and correct left/right placement. The revised patterns, live multiplayer, the game-specific script compiler and physical playback remain unverified. A successful socket send only establishes transmission.
- Pilot walking has no dedicated step cue. Titan strides use animation, speed and ground contact. Blast proximity, reload detection and time shifts are estimates. Controller rumble is a separate fallback.
- A checkpoint lacks the grenade storage callback. Multiplayer uses ordinary pilot death for falls and has no campaign time device, dash callback or storage callback. A confirmed piloted Titan loss has a separate pattern.
- OpenXR Vibrations merges hands for 5 ms, or 30 ms within 500 ms of a game effect. A named cue clears pending rumble for at least 95 ms and through its nominal end. Independent named actions may overlap. The mock checks repeated callbacks, automatic fire during a slide, release, respawn, loss of view and VM shutdown.
- Each request ends within 200 ms. Reset or disconnect clears queued effects. An in-flight request can finish. With transport blocked, the test checks that the oldest 18 of 50 queued events are dropped, the remaining 32 expire and a new event is delivered after recovery.

Run [the software tests](../DEVELOPING.md#tests) to check this table. After reviewing any intentional changes, run `python3 tests/coverage.py --write` from the repository root.
