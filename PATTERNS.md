# TrueGear vest effects

Each row is one Player message. Read the stages from left to right. For example, `0–55 ms · 70 · 0 1` means motors 0 and 1 vibrate at strength 70 for the first 55 milliseconds.

Left and right are from the wearer’s perspective. Motors 0–19 are on the front and 100–119 on the back. The table shows full charge and a source directly ahead at mid-height. Distance, direction and charge can change the pattern. Enemy footsteps use the bottom row in game. Controller feedback is separate.

| Effect | Log name | Time · strength · motors |
| --- | --- | --- |
| Start wallrun | `begin_wallrun` | 0–50 ms · 32 · 12 15 112 115 → 50–100 ms · 42 · 8 11 108 111 → 100–150 ms · 32 · 4 7 104 107 |
| Direct hit on the pilot | `body_hit` | 0–110 ms · 100 · 10 9 |
| Charge Plasma Railgun | `charge_railgun` | 0–40 ms · 60 · 100 103 → 40–80 ms · 80 · 0 3 |
| Charge Rifle, left | `charge_rifle_l` | 0–40 ms · 60 · 100 104 → 40–80 ms · 80 · 0 4 |
| Charge Rifle, right | `charge_rifle_r` | 0–40 ms · 60 · 103 107 → 40–80 ms · 80 · 3 7 |
| Draw primary weapon, left | `draw_primary_l` | 0–50 ms · 21 · 108 112 → 55–115 ms · 28 · 0 4 |
| Draw primary weapon, right | `draw_primary_r` | 0–50 ms · 21 · 111 115 → 55–115 ms · 28 · 3 7 |
| Draw secondary weapon, left | `draw_secondary_l` | 0–45 ms · 21 · 16 → 50–105 ms · 28 · 8 12 |
| Draw secondary weapon, right | `draw_secondary_r` | 0–45 ms · 21 · 19 → 50–105 ms · 28 · 11 15 |
| End wallrun | `end_wallrun` | 0–60 ms · 42 · 100 103 104 107 → 60–130 ms · 32 · 8 11 12 15 112 115 |
| Enemy Titan footstep | `enemy_footstep` | 0–105 ms · 70 · 11 10 9 8 |
| Explosion | `explosion` | 0–90 ms · 80 · 11 10 9 8 → 90–160 ms · 40 · 11 8 |
| Fatal fall or quick reset | `falling_die` | 0–40 ms · 60 · 0 1 2 3 100 101 102 103 → 40–80 ms · 70 · 4 5 6 7 104 105 106 107 → 80–120 ms · 80 · 8 9 10 11 108 109 110 111 → 120–160 ms · 90 · 12 13 14 15 112 113 114 115 → 160–200 ms · 100 · 16 17 18 19 116 117 118 119 |
| Stow grenade | `grenade_store` | 0–55 ms · 21 · 9 10 → 65–125 ms · 28 · 13 14 |
| Grab grenade | `grenade_take` | 0–50 ms · 21 · 13 14 → 55–115 ms · 28 · 9 10 |
| Throw grenade | `grenade_throw` | 0–50 ms · 34 · 104 107 → 50–110 ms · 45 · 0 3 |
| Healing | `healing` | 0–55 ms · 16 · 13 14 → 55–115 ms · 24 · 9 10 → 115–180 ms · 32 · 5 6 |
| Low-health heartbeat | `heartbeat` | 0–55 ms · 32 · 5 9 → 105–150 ms · 24 · 5 |
| Directional impact | `impact` | 0–65 ms · 65 · 10 9 → 75–110 ms · 32 · 10 9 |
| Dodge | `player_dodge` | 0–55 ms · 55 · 8 11 108 111 → 55–110 ms · 41 · 9 10 109 110 |
| Embark | `player_enter_titan` | 0–55 ms · 35 · 100 103 116 119 → 55–115 ms · 53 · 4 7 12 15 → 120–190 ms · 70 · 5 6 9 10 |
| Disembark | `player_exit_titan` | 0–50 ms · 70 · 5 6 9 10 → 55–110 ms · 53 · 4 7 12 15 → 115–180 ms · 35 · 100 103 116 119 |
| Jump or double jump | `player_jump` | 0–85 ms · 70 · 104 107 109 110 113 114 13 14 → 85–135 ms · 53 · 104 105 106 107 5 6 9 10 |
| Pilot death | `player_killed` | 0–40 ms · 100 · 16 17 18 19 116 117 118 119 → 40–80 ms · 95 · 12 13 14 15 112 113 114 115 → 80–120 ms · 90 · 8 9 10 11 108 109 110 111 → 120–160 ms · 85 · 4 5 6 7 104 105 106 107 → 160–200 ms · 80 · 0 1 2 3 100 101 102 103 |
| Land | `player_land` | 0–55 ms · 75 · 16 19 116 119 → 55–110 ms · 56 · 8 9 10 11 108 109 110 111 |
| Mantle | `player_mantle` | 0–50 ms · 45 · 0 3 100 103 → 50–105 ms · 45 · 104 107 108 111 → 105–165 ms · 34 · 9 10 13 14 |
| Slide | `player_slide` | 0–60 ms · 53 · 13 14 17 18 → 60–120 ms · 70 · 12 15 112 115 → 120–200 ms · 53 · 113 114 116 117 118 119 |
| Spawn | `player_spawned` | 0–120 ms · 32 · 5 6 9 10 |
| Automatic or burst fire, left | `recoil_automatic_l` | 0–55 ms · 72 · 0 1 4 100 104 |
| Automatic or burst fire, right | `recoil_automatic_r` | 0–55 ms · 72 · 3 2 7 103 107 |
| Heavy weapon, left | `recoil_heavy_l` | 0–80 ms · 86 · 0 1 4 5 100 104 105 → 80–130 ms · 65 · 100 101 104 105 → 130–155 ms · 43 · 108 109 |
| Heavy weapon, right | `recoil_heavy_r` | 0–80 ms · 86 · 3 2 7 6 103 107 106 → 80–130 ms · 65 · 103 102 107 106 → 130–155 ms · 43 · 111 110 |
| Pistol, left | `recoil_pistol_l` | 0–70 ms · 78 · 0 1 100 104 → 70–105 ms · 59 · 100 101 |
| Pistol, right | `recoil_pistol_r` | 0–70 ms · 78 · 3 2 103 107 → 70–105 ms · 59 · 103 102 |
| Rifle, left | `recoil_rifle_l` | 0–75 ms · 82 · 0 1 4 5 100 104 → 75–115 ms · 62 · 100 104 105 |
| Rifle, right | `recoil_rifle_r` | 0–75 ms · 82 · 3 2 7 6 103 107 → 75–115 ms · 62 · 103 107 106 |
| Shotgun, left | `recoil_shotgun_l` | 0–90 ms · 90 · 0 1 4 5 100 101 104 105 → 90–145 ms · 68 · 4 5 104 105 108 109 → 145–180 ms · 45 · 8 9 108 109 |
| Shotgun, right | `recoil_shotgun_r` | 0–90 ms · 90 · 3 2 7 6 103 102 107 106 → 90–145 ms · 68 · 7 6 107 106 111 110 → 145–180 ms · 45 · 11 10 111 110 |
| Titan gunfire | `recoil_titan` | 0–45 ms · 65 · 0 3 4 7 → 45–100 ms · 49 · 100 103 104 107 |
| Shoulder rockets | `recoil_titan_rockets` | 0–50 ms · 80 · 0 3 100 103 → 70–110 ms · 60 · 104 105 106 107 → 110–140 ms · 40 · 108 111 |
| Insert magazine, left | `reload_magazine_in_l` | 0–45 ms · 19 · 12 112 → 45–90 ms · 29 · 8 108 → 105–165 ms · 38 · 4 5 104 |
| Insert magazine, right | `reload_magazine_in_r` | 0–45 ms · 19 · 15 115 → 45–90 ms · 29 · 11 111 → 105–165 ms · 38 · 7 6 107 |
| Remove magazine, left | `reload_magazine_out_l` | 0–45 ms · 38 · 4 5 104 → 55–100 ms · 29 · 8 108 → 105–150 ms · 19 · 12 112 |
| Remove magazine, right | `reload_magazine_out_r` | 0–45 ms · 38 · 7 6 107 → 55–100 ms · 29 · 11 111 → 105–150 ms · 19 · 15 115 |
| Rack weapon, left | `reload_rack_l` | 0–45 ms · 38 · 0 100 104 → 90–145 ms · 29 · 0 1 |
| Rack weapon, right | `reload_rack_r` | 0–45 ms · 38 · 3 103 107 → 90–145 ms · 29 · 3 2 |
| Shield damage | `shield_damage` | 0–55 ms · 55 · 4 7 8 11 → 75–120 ms · 41 · 5 6 |
| Time shift | `timeshift` | 0–55 ms · 55 · 101 102 → 60–115 ms · 55 · 9 10 → 120–180 ms · 41 · 113 114 |
| Charge time shift | `timeshift_charge` | 0–55 ms · 29 · 108 111 → 60–130 ms · 38 · 109 110 |
| Core active | `titan_core_active` | 0–60 ms · 70 · 109 110 9 10 → 60–125 ms · 70 · 8 11 108 111 → 125–195 ms · 53 · 0 3 100 103 16 19 116 119 |
| Core charging | `titan_core_charge` | 0–50 ms · 35 · 13 14 113 114 → 50–105 ms · 53 · 9 10 109 110 → 105–165 ms · 70 · 5 6 105 106 |
| Core ready | `titan_core_ready` | 0–55 ms · 70 · 101 102 → 115–175 ms · 70 · 101 102 |
| Titan destroyed | `titan_destroyed` | 0–65 ms · 85 · 0 3 100 103 → 70–125 ms · 64 · 5 6 105 106 → 135–200 ms · 42 · 12 15 112 115 |
| Titan flight | `titan_flight` | 0–75 ms · 65 · 16 19 116 119 → 75–140 ms · 49 · 12 15 112 115 → 140–200 ms · 32 · 104 107 108 111 |
| Your Titan’s footstep | `titan_footstep` | 0–65 ms · 45 · 116 117 118 119 → 90–145 ms · 22 · 16 19 |
| Titan damage | `titan_hit` | 0–80 ms · 85 · 4 7 8 11 → 80–165 ms · 64 · 104 107 108 111 |
| Laser Core | `titan_laser` | 0–55 ms · 53 · 101 102 → 55–155 ms · 70 · 1 2 → 155–200 ms · 35 · 5 6 |
| Titan melee | `titan_melee` | 0–45 ms · 53 · 12 15 104 107 108 111 → 45–105 ms · 70 · 0 3 4 7 → 105–155 ms · 53 · 5 6 9 10 105 106 |
| Deploy shield | `titan_shield_start` | 0–60 ms · 53 · 13 14 → 60–115 ms · 70 · 8 9 10 11 → 115–185 ms · 70 · 0 1 2 3 |
| Titan tactical ability | `titan_tactical` | 0–45 ms · 70 · 8 108 → 65–110 ms · 70 · 11 111 → 135–185 ms · 53 · 8 11 108 111 |
| Titan landing | `titanfall` | 0–65 ms · 75 · 11 10 9 8 → 95–160 ms · 56 · 18 17 |
| Zipline grab | `zipline` | 0–55 ms · 42 · 12 13 14 15 112 113 114 115 → 70–135 ms · 42 · 8 9 10 11 108 109 110 111 → 140–195 ms · 32 · 0 3 100 103 104 107 |
| SMG left | `recoil_smg_l` | 0–43 ms · 58 · 0 4 100 |
| SMG right | `recoil_smg_r` | 0–43 ms · 58 · 3 7 103 |
| LMG left | `recoil_lmg_l` | 0–47 ms · 77 · 0 1 100 104 105 → 47–73 ms · 58 · 104 108 |
| LMG right | `recoil_lmg_r` | 0–47 ms · 77 · 3 2 103 107 106 → 47–73 ms · 58 · 107 111 |
| Sniper left | `recoil_sniper_l` | 0–61 ms · 89 · 0 4 100 104 → 61–125 ms · 67 · 104 105 108 → 128–178 ms · 44 · 109 112 |
| Sniper right | `recoil_sniper_r` | 0–61 ms · 89 · 3 7 103 107 → 61–125 ms · 67 · 107 106 111 → 128–178 ms · 44 · 110 115 |
| Anti-Titan weapon left | `recoil_antititan_l` | 0–70 ms · 88 · 0 1 4 100 101 104 → 71–133 ms · 66 · 100 104 108 112 → 146–193 ms · 44 · 8 12 |
| Anti-Titan weapon right | `recoil_antititan_r` | 0–70 ms · 88 · 3 2 7 103 102 107 → 71–133 ms · 66 · 103 107 111 115 → 146–193 ms · 44 · 11 15 |
| Grenadier left | `recoil_special_l` | 0–45 ms · 74 · 1 5 100 105 → 66–133 ms · 56 · 8 9 108 |
| Grenadier right | `recoil_special_r` | 0–45 ms · 74 · 2 6 103 106 → 66–133 ms · 56 · 11 10 111 |
| Double jump | `player_double_jump` | 0–49 ms · 66 · 112 115 116 119 → 49–99 ms · 50 · 108 111 → 99–145 ms · 33 · 100 103 |
| Phase shift starts | `player_phase_in` | 0–47 ms · 39 · 4 7 12 15 → 47–103 ms · 52 · 104 107 112 115 → 103–158 ms · 26 · 109 110 |
| Phase shift ends | `player_phase_out` | 0–58 ms · 26 · 109 110 → 58–110 ms · 39 · 104 107 112 115 → 110–160 ms · 52 · 4 7 12 15 |
| Execution sequence starts | `player_execution` | 0–50 ms · 54 · 104 107 108 111 → 76–137 ms · 72 · 4 5 6 7 → 142–180 ms · 36 · 9 10 |
| Pilot melee | `player_melee` | 0–48 ms · 41 · 101 102 105 106 → 48–108 ms · 54 · 4 7 |
| Wall hang starts | `player_wall_hang` | 0–52 ms · 39 · 0 3 104 107 → 55–130 ms · 29 · 8 11 112 115 |
| Shield reaches zero | `shield_broken` | 0–53 ms · 76 · 5 6 9 10 → 53–106 ms · 57 · 4 7 8 11 → 120–170 ms · 38 · 108 111 112 115 |
| First shield points return | `shield_restored` | 0–63 ms · 21 · 12 15 108 111 → 63–119 ms · 32 · 8 11 → 119–180 ms · 42 · 5 6 |
| Core expires | `titan_core_end` | 0–63 ms · 50 · 101 102 105 106 → 63–117 ms · 38 · 109 110 → 117–190 ms · 25 · 113 114 117 118 |
| Titan enters doomed state | `titan_doomed` | 0–65 ms · 82 · 8 11 108 111 113 114 → 115–196 ms · 82 · 4 7 104 107 109 110 |
| Vortex Shield deploys | `shield_vortex` | 0–55 ms · 45 · 4 5 9 → 55–105 ms · 60 · 6 7 10 → 105–160 ms · 45 · 9 10 13 14 |
| Heat Shield deploys | `shield_heat` | 0–55 ms · 31 · 12 13 14 15 → 55–110 ms · 47 · 9 10 → 110–180 ms · 62 · 1 2 5 6 |
| Particle Wall deploys | `shield_wall` | 0–55 ms · 44 · 1 2 5 6 → 55–117 ms · 59 · 0 3 4 7 → 117–164 ms · 29 · 8 11 |
| Sword block starts | `shield_sword` | 0–46 ms · 43 · 12 13 → 46–102 ms · 57 · 9 6 → 102–148 ms · 43 · 2 3 103 |
| Gun Shield deploys | `shield_gun` | 0–60 ms · 45 · 5 6 105 106 → 67–135 ms · 60 · 0 1 2 3 4 7 |
| Plasma Railgun discharge | `titan_rail_shot` | 0–66 ms · 87 · 0 3 100 103 104 107 → 66–119 ms · 65 · 105 106 109 110 → 119–182 ms · 43 · 112 115 |
| Predator Cannon | `titan_predator` | 0–38 ms · 64 · 4 7 104 107 → 38–58 ms · 32 · 105 106 |
| Thermite Launcher | `titan_thermite` | 0–65 ms · 86 · 8 9 10 11 108 111 → 65–135 ms · 65 · 112 113 114 115 → 135–198 ms · 43 · 16 19 116 119 |
| Leadwall | `titan_leadwall` | 0–64 ms · 84 · 0 1 2 3 100 101 102 103 → 64–129 ms · 63 · 4 7 8 11 104 107 → 129–175 ms · 42 · 12 15 |
| Splitter Rifle | `titan_splitter` | 0–40 ms · 63 · 5 6 101 102 → 40–76 ms · 47 · 0 3 104 107 |
