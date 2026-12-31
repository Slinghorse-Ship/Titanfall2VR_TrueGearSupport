# Additional campaign patterns in 0.2.10

Every step lasts 48 ms. The second and third steps use 75% and 50% of the first strength. Indices 0–19 refer to the front, 100–119 to the back. The default configuration plays Shake only.

| Key | Strength | Motor sequence |
| --- | ---: | --- |
| `titan_gun_shield_impact` | 67 | 3 7 11 → 6 10 107 |
| `titan_heat_shield_impact` | 63 | 12 15 9 10 → 4 7 5 6 |
| `titan_particle_wall_impact` | 61 | 4 7 8 11 → 0 3 12 15 |
| `titan_sword_block_impact` | 71 | 12 9 6 → 3 103 107 |
| `titan_vortex_shield_impact` | 64 | 4 7 12 15 → 5 6 9 10 |
| `titan_vortex_shield_reflect` | 80 | 105 106 109 110 → 1 2 5 6 → 0 3 4 7 |
| `vr_item_grabbed_left` | 42 | 4 104 → 8 108 |
| `vr_item_grabbed_right` | 42 | 7 107 → 11 111 |
| `combat_damage_taken_nondirectional` | 65 | 5 6 105 106 → 9 10 109 110 |
| `vr_slot_item_taken_left_shoulder` | 53 | 100 101 → 0 4 |
| `vr_slot_item_stored_left_shoulder` | 41 | 0 4 → 100 101 |
| `vr_ammo_pouch_taken_left_shoulder` | 46 | 100 101 → 104 105 → 0 4 |
| `vr_slot_item_taken_right_shoulder` | 53 | 102 103 → 3 7 |
| `vr_slot_item_stored_right_shoulder` | 41 | 3 7 → 102 103 |
| `vr_ammo_pouch_taken_right_shoulder` | 46 | 102 103 → 106 107 → 3 7 |
| `vr_slot_item_taken_shoulders` | 53 | 100 103 → 0 3 |
| `vr_slot_item_stored_shoulders` | 41 | 0 3 → 100 103 |
| `vr_ammo_pouch_taken_shoulders` | 46 | 100 103 → 104 107 → 0 3 |
| `vr_slot_item_taken_left_hip` | 53 | 116 112 → 16 12 |
| `vr_slot_item_stored_left_hip` | 41 | 16 12 → 116 112 |
| `vr_slot_item_taken_right_hip` | 53 | 119 115 → 19 15 |
| `vr_slot_item_stored_right_hip` | 41 | 19 15 → 119 115 |
