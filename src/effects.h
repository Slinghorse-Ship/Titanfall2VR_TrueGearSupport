#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace tg {
// These are TrueGear Player Shake values. They are not raw BLE bytes.
constexpr int kMinimumStrength = 14;
constexpr int kControllerMax = 75;
constexpr int kChargeMax = 80;
constexpr int kEffectMax = 90;
constexpr int kFullStrength = 100;

inline bool deathCue(const std::string& key) {
    return key=="player_killed" || key=="falling_die";
}

inline bool fullStrength(const std::string& key) {
    return key=="body_hit" || deathCue(key);
}

// Each timeline is one Player request, never a set of delayed worker jobs.
// Times are absolute offsets in ms. No phase outlives the 200 ms envelope.
struct Track {
    int start, end, strength;
    std::vector<int> motors;
};
using Pattern = std::vector<Track>;
constexpr int kMaxTime = 200;
constexpr int kMaxTracks = 3;
constexpr int kVestRows = 5;

// One bounded Player request. Activate the same physical row on both
// panels together, then advance by one row without overlapping motors.
inline Pattern deathWave(bool falling) {
    Pattern pattern;
    for (int step=0; step<kVestRows; ++step) {
        const int row = falling ? step : kVestRows-1-step;
        const int start = step*40;
        const int strength = falling ? 60+10*step : kFullStrength-5*step;
        Track t{start,start+40,strength,{}};
        for (int base : {0,100})
            for (int column=0; column<4; ++column)
                t.motors.push_back(base+4*row+column);
        pattern.push_back(t);
    }
    return pattern;
}

inline int peak(const Pattern& pattern) {
    int result = 0;
    for (const auto& t : pattern) result = std::max(result,t.strength);
    return result;
}

// Nominal strengths for effects that scale with gain.
inline int nominal(const std::string& key) {
    if (key.rfind("recoil_smg_",0)==0) return 58;
    if (key.rfind("recoil_lmg_",0)==0) return 77;
    if (key.rfind("recoil_sniper_",0)==0) return 89;
    if (key.rfind("recoil_antititan_",0)==0) return 88;
    if (key.rfind("recoil_special_",0)==0) return 74;
    if (key=="player_double_jump") return 66;
    if (key=="player_phase_in") return 52;
    if (key=="player_phase_out") return 52;
    if (key=="player_execution") return 72;
    if (key=="player_melee") return 54;
    if (key=="player_wall_hang") return 39;
    if (key=="shield_broken") return 76;
    if (key=="shield_restored") return 42;
    if (key=="titan_core_end") return 50;
    if (key=="titan_doomed") return 82;
    if (key=="shield_vortex") return 60;
    if (key=="shield_heat") return 62;
    if (key=="shield_wall") return 59;
    if (key=="shield_sword") return 57;
    if (key=="shield_gun") return 60;
    if (key=="titan_rail_shot") return 87;
    if (key=="titan_predator") return 64;
    if (key=="titan_thermite") return 86;
    if (key=="titan_leadwall") return 84;
    if (key=="titan_splitter") return 63;
    if (key.rfind("draw_",0)==0 || key=="grenade_take" || key=="grenade_store") return 28;
    if (key=="heartbeat" || key=="healing" || key=="player_spawned") return 32;
    if (key.rfind("reload_",0)==0 || key=="timeshift_charge") return 38;
    if (key=="zipline" || key=="begin_wallrun" || key=="end_wallrun") return 42;
    if (key=="titan_footstep" || key=="player_mantle" || key=="grenade_throw") return 45;
    if (key.rfind("recoil_automatic_",0)==0) return 72;
    if (key=="shield_damage" || key=="player_dodge" || key=="timeshift") return 55;
    if (key.rfind("recoil_pistol_",0)==0) return 78;
    if (key.rfind("recoil_rifle_",0)==0) return 82;
    if (key.rfind("recoil_heavy_",0)==0) return 86;
    if (key=="impact" || key=="recoil_titan" || key=="titan_flight") return 65;
    if (key=="player_land" || key=="titanfall") return 75;
    if (key=="recoil_titan_rockets" || key=="explosion") return 80;
    if (key=="titan_hit" || key=="titan_destroyed") return 85;
    if (key.rfind("recoil_shotgun_",0)==0) return kEffectMax;
    if (key=="titan_gun_shield_impact") return 67;
    if (key=="titan_heat_shield_impact") return 63;
    if (key=="titan_particle_wall_impact") return 61;
    if (key=="titan_sword_block_impact") return 71;
    if (key=="titan_vortex_shield_impact") return 64;
    if (key=="titan_vortex_shield_reflect") return 80;
    if (key=="vr_item_grabbed_left") return 42;
    if (key=="vr_item_grabbed_right") return 42;
    if (key=="combat_damage_taken_nondirectional") return 65;
    if (key=="vr_slot_item_taken_left_shoulder") return 53;
    if (key=="vr_slot_item_stored_left_shoulder") return 41;
    if (key=="vr_ammo_pouch_taken_left_shoulder") return 46;
    if (key=="vr_slot_item_taken_right_shoulder") return 53;
    if (key=="vr_slot_item_stored_right_shoulder") return 41;
    if (key=="vr_ammo_pouch_taken_right_shoulder") return 46;
    if (key=="vr_slot_item_taken_shoulders") return 53;
    if (key=="vr_slot_item_stored_shoulders") return 41;
    if (key=="vr_ammo_pouch_taken_shoulders") return 46;
    if (key=="vr_slot_item_taken_left_hip") return 53;
    if (key=="vr_slot_item_stored_left_hip") return 41;
    if (key=="vr_slot_item_taken_right_hip") return 53;
    if (key=="vr_slot_item_stored_right_hip") return 41;
    return 70;
}

// Draw each hand pattern on the wearer's left, then mirror each 4-wide
// row independently on both faces. Keep the order of the phases.
inline Pattern handPattern(const std::string& action, int hi, int mid, int lo) {
    if (action=="recoil_smg") return {{0,43,hi,{0,4,100}}};
    if (action=="recoil_lmg") return {{0,47,hi,{0,1,100,104,105}}, {47,73,mid,{104,108}}};
    if (action=="recoil_sniper") return {{0,61,hi,{0,4,100,104}}, {61,125,mid,{104,105,108}}, {128,178,lo,{109,112}}};
    if (action=="recoil_antititan") return {{0,70,hi,{0,1,4,100,101,104}}, {71,133,mid,{100,104,108,112}}, {146,193,lo,{8,12}}};
    if (action=="recoil_special") return {{0,45,hi,{1,5,100,105}}, {66,133,mid,{8,9,108}}};
    if (action=="draw_primary") return {{0,50,mid,{108,112}}, {55,115,hi,{0,4}}};
    if (action=="draw_secondary") return {{0,45,mid,{16}}, {50,105,hi,{8,12}}};
    // Follow the weapon-side flank down to the belt. Insertion travels back
    // up to a firmer seat. The slide moves back and returns after a gap.
    if (action=="reload_magazine_out") return {{0,45,hi,{4,5,104}}, {55,100,mid,{8,108}}, {105,150,lo,{12,112}}};
    if (action=="reload_magazine_in") return {{0,45,lo,{12,112}}, {45,90,mid,{8,108}}, {105,165,hi,{4,5,104}}};
    if (action=="reload_rack") return {{0,45,hi,{0,100,104}}, {90,145,mid,{0,1}}};
    // Start both panels together so a short shot never relies on a delayed
    // rear phase. Keep bursts within 55 ms. Slower cues get a wider onset
    // and a longer tail, with the largest footprint reserved for the shotgun.
    if (action=="recoil_automatic") return {{0,55,hi,{0,1,4,100,104}}};
    if (action=="recoil_pistol") return {{0,70,hi,{0,1,100,104}}, {70,105,mid,{100,101}}};
    if (action=="recoil_rifle") return {{0,75,hi,{0,1,4,5,100,104}}, {75,115,mid,{100,104,105}}};
    if (action=="recoil_heavy") return {{0,80,hi,{0,1,4,5,100,104,105}}, {80,130,mid,{100,101,104,105}},
                                       {130,155,lo,{108,109}}};
    if (action=="recoil_shotgun") return {{0,90,hi,{0,1,4,5,100,101,104,105}},
                                         {90,145,mid,{4,5,104,105,108,109}}, {145,180,lo,{8,9,108,109}}};
    if (action=="charge_rifle") return {{0,40,mid,{100,104}}, {40,80,hi,{0,4}}};
    return {};
}

inline Pattern timeline(const std::string& key, float gain, float yaw, float height) {
    const bool body = key=="body_hit";
    int hi = fullStrength(key) ? kFullStrength : int(std::round(std::clamp(
        gain * nominal(key), float(kMinimumStrength), float(kEffectMax))));
    if (key=="charge_railgun" || key=="charge_rifle_l" || key=="charge_rifle_r")
        hi = kMinimumStrength + int(std::round(std::min(gain,1.f) * (kChargeMax-kMinimumStrength)));
    const int mid = std::max(kMinimumStrength,(hi*3+2)/4);
    const int lo = std::max(kMinimumStrength,hi/2);

    if (key=="titan_gun_shield_impact") return {{0,48,hi,{3,7,11}}, {48,96,mid,{6,10,107}}};
    if (key=="titan_heat_shield_impact") return {{0,48,hi,{12,15,9,10}}, {48,96,mid,{4,7,5,6}}};
    if (key=="titan_particle_wall_impact") return {{0,48,hi,{4,7,8,11}}, {48,96,mid,{0,3,12,15}}};
    if (key=="titan_sword_block_impact") return {{0,48,hi,{12,9,6}}, {48,96,mid,{3,103,107}}};
    if (key=="titan_vortex_shield_impact") return {{0,48,hi,{4,7,12,15}}, {48,96,mid,{5,6,9,10}}};
    if (key=="titan_vortex_shield_reflect") return {{0,48,hi,{105,106,109,110}}, {48,96,mid,{1,2,5,6}}, {96,144,lo,{0,3,4,7}}};
    if (key=="vr_item_grabbed_left") return {{0,48,hi,{4,104}}, {48,96,mid,{8,108}}};
    if (key=="vr_item_grabbed_right") return {{0,48,hi,{7,107}}, {48,96,mid,{11,111}}};
    if (key=="combat_damage_taken_nondirectional") return {{0,48,hi,{5,6,105,106}}, {48,96,mid,{9,10,109,110}}};
    if (key=="vr_slot_item_taken_left_shoulder") return {{0,48,hi,{100,101}}, {48,96,mid,{0,4}}};
    if (key=="vr_slot_item_stored_left_shoulder") return {{0,48,hi,{0,4}}, {48,96,mid,{100,101}}};
    if (key=="vr_ammo_pouch_taken_left_shoulder") return {{0,48,hi,{100,101}}, {48,96,mid,{104,105}}, {96,144,lo,{0,4}}};
    if (key=="vr_slot_item_taken_right_shoulder") return {{0,48,hi,{102,103}}, {48,96,mid,{3,7}}};
    if (key=="vr_slot_item_stored_right_shoulder") return {{0,48,hi,{3,7}}, {48,96,mid,{102,103}}};
    if (key=="vr_ammo_pouch_taken_right_shoulder") return {{0,48,hi,{102,103}}, {48,96,mid,{106,107}}, {96,144,lo,{3,7}}};
    if (key=="vr_slot_item_taken_shoulders") return {{0,48,hi,{100,103}}, {48,96,mid,{0,3}}};
    if (key=="vr_slot_item_stored_shoulders") return {{0,48,hi,{0,3}}, {48,96,mid,{100,103}}};
    if (key=="vr_ammo_pouch_taken_shoulders") return {{0,48,hi,{100,103}}, {48,96,mid,{104,107}}, {96,144,lo,{0,3}}};
    if (key=="vr_slot_item_taken_left_hip") return {{0,48,hi,{116,112}}, {48,96,mid,{16,12}}};
    if (key=="vr_slot_item_stored_left_hip") return {{0,48,hi,{16,12}}, {48,96,mid,{116,112}}};
    if (key=="vr_slot_item_taken_right_hip") return {{0,48,hi,{119,115}}, {48,96,mid,{19,15}}};
    if (key=="vr_slot_item_stored_right_hip") return {{0,48,hi,{19,15}}, {48,96,mid,{119,115}}};
    if (key.size()>2 && key[key.size()-2]=='_' && (key.back()=='l' || key.back()=='r')) {
        auto pattern = handPattern(key.substr(0,key.size()-2),hi,mid,lo);
        if (key.back()=='r')
            for (auto& t : pattern)
                for (auto& motor : t.motors) motor ^= 3;
        return pattern;
    }

    // Counterclockwise yaw, eight sectors, five rows. A direct hit stays
    // sharply localized. Blast and landing tails stay in the same sector.
    if (body || key=="impact" || key=="explosion" || key=="titanfall" || key=="enemy_footstep") {
        constexpr int ring[] = {2,1,0,100,101,102,103,3};
        const int sector = (8 + int(std::round(std::fmod(yaw,360.f)/45))) % 8;
        const int row = 2 - int(std::round(std::clamp(height,-.5f,.5f)*4));
        auto at = [&](int delta, int level) { return ring[(sector+delta+8)%8] + 4*level; };
        const int a = at(0,row), b = at(1,row);
        if (body) return {{0,110,hi,{a,b}}};
        if (key=="impact") return {{0,65,hi,{a,b}}, {75,110,lo,{a,b}}};
        const std::vector<int> wide{at(-1,row),a,b,at(2,row)};
        if (key=="enemy_footstep") return {{0,105,hi,wide}};
        if (key=="explosion") return {{0,90,hi,wide}, {90,160,lo,{at(-1,row),at(2,row)}}};
        return {{0,65,hi,wide}, {95,160,mid,{at(0,4),at(1,4)}}};
    }

    // Pilot and movement. Keep the six back motors at takeoff, then lift toward the shoulders.
    if (key=="player_double_jump") return {{0,49,hi,{112,115,116,119}}, {49,99,mid,{108,111}}, {99,145,lo,{100,103}}};
    if (key=="player_phase_in") return {{0,47,mid,{4,7,12,15}}, {47,103,hi,{104,107,112,115}}, {103,158,lo,{109,110}}};
    if (key=="player_phase_out") return {{0,58,lo,{109,110}}, {58,110,mid,{104,107,112,115}}, {110,160,hi,{4,7,12,15}}};
    if (key=="player_execution") return {{0,50,mid,{104,107,108,111}}, {76,137,hi,{4,5,6,7}}, {142,180,lo,{9,10}}};
    if (key=="player_melee") return {{0,48,mid,{101,102,105,106}}, {48,108,hi,{4,7}}};
    if (key=="player_wall_hang") return {{0,52,hi,{0,3,104,107}}, {55,130,mid,{8,11,112,115}}};
    if (key=="shield_broken") return {{0,53,hi,{5,6,9,10}}, {53,106,mid,{4,7,8,11}}, {120,170,lo,{108,111,112,115}}};
    if (key=="shield_restored") return {{0,63,lo,{12,15,108,111}}, {63,119,mid,{8,11}}, {119,180,hi,{5,6}}};
    if (key=="titan_core_end") return {{0,63,hi,{101,102,105,106}}, {63,117,mid,{109,110}}, {117,190,lo,{113,114,117,118}}};
    if (key=="titan_doomed") return {{0,65,hi,{8,11,108,111,113,114}}, {115,196,hi,{4,7,104,107,109,110}}};
    if (key=="shield_vortex") return {{0,55,mid,{4,5,9}}, {55,105,hi,{6,7,10}}, {105,160,mid,{9,10,13,14}}};
    if (key=="shield_heat") return {{0,55,lo,{12,13,14,15}}, {55,110,mid,{9,10}}, {110,180,hi,{1,2,5,6}}};
    if (key=="shield_wall") return {{0,55,mid,{1,2,5,6}}, {55,117,hi,{0,3,4,7}}, {117,164,lo,{8,11}}};
    if (key=="shield_sword") return {{0,46,mid,{12,13}}, {46,102,hi,{9,6}}, {102,148,mid,{2,3,103}}};
    if (key=="shield_gun") return {{0,60,mid,{5,6,105,106}}, {67,135,hi,{0,1,2,3,4,7}}};
    if (key=="titan_rail_shot") return {{0,66,hi,{0,3,100,103,104,107}}, {66,119,mid,{105,106,109,110}}, {119,182,lo,{112,115}}};
    if (key=="titan_predator") return {{0,38,hi,{4,7,104,107}}, {38,58,lo,{105,106}}};
    if (key=="titan_thermite") return {{0,65,hi,{8,9,10,11,108,111}}, {65,135,mid,{112,113,114,115}}, {135,198,lo,{16,19,116,119}}};
    if (key=="titan_leadwall") return {{0,64,hi,{0,1,2,3,100,101,102,103}}, {64,129,mid,{4,7,8,11,104,107}}, {129,175,lo,{12,15}}};
    if (key=="titan_splitter") return {{0,40,hi,{5,6,101,102}}, {40,76,mid,{0,3,104,107}}};
    if (key=="heartbeat") return {{0,55,hi,{5,9}}, {105,150,mid,{5}}};
    if (key=="healing") return {{0,55,lo,{13,14}}, {55,115,mid,{9,10}}, {115,180,hi,{5,6}}};
    if (key=="player_spawned") return {{0,120,hi,{5,6,9,10}}};
    if (key=="player_jump") return {{0,85,hi,{104,107,109,110,113,114,13,14}},
                                    {85,135,mid,{104,105,106,107,5,6,9,10}}};
    // Wrap from the lower abdomen around both hips to the lower back.
    // The landing and slide use separate motors during the impact.
    if (key=="player_slide") return {{0,60,mid,{13,14,17,18}}, {60,120,hi,{12,15,112,115}},
                                     {120,200,mid,{113,114,116,117,118,119}}};
    if (key=="player_land") return {{0,55,hi,{16,19,116,119}}, {55,110,mid,{8,9,10,11,108,109,110,111}}};
    if (key=="player_mantle") return {{0,50,hi,{0,3,100,103}}, {50,105,hi,{104,107,108,111}},
                                      {105,165,mid,{9,10,13,14}}};
    // No reliable side signal for dash or wallrun. Keep both flanks balanced.
    if (key=="player_dodge") return {{0,55,hi,{8,11,108,111}}, {55,110,mid,{9,10,109,110}}};
    if (key=="begin_wallrun") return {{0,50,mid,{12,15,112,115}}, {50,100,hi,{8,11,108,111}},
                                      {100,150,mid,{4,7,104,107}}};
    if (key=="end_wallrun") return {{0,60,hi,{100,103,104,107}}, {60,130,mid,{8,11,12,15,112,115}}};
    // Brace the abdomen and back, then transfer the pull to the shoulders.
    if (key=="zipline") return {{0,55,hi,{12,13,14,15,112,113,114,115}},
                                {70,135,hi,{8,9,10,11,108,109,110,111}},
                                {140,195,mid,{0,3,100,103,104,107}}};
    if (deathCue(key)) return deathWave(key=="falling_die");
    if (key=="grenade_take") return {{0,50,mid,{13,14}}, {55,115,hi,{9,10}}};
    if (key=="grenade_store") return {{0,55,mid,{9,10}}, {65,125,hi,{13,14}}};
    if (key=="grenade_throw") return {{0,50,mid,{104,107}}, {50,110,hi,{0,3}}};
    if (key=="timeshift_charge") return {{0,55,mid,{108,111}}, {60,130,hi,{109,110}}};
    if (key=="timeshift") return {{0,55,hi,{101,102}}, {60,115,hi,{9,10}}, {120,180,mid,{113,114}}};

    // Titan. Enter closes around the pilot, exit opens outward. The core
    // uses two taps for ready, a rising back sweep, then a radial release.
    if (key=="player_enter_titan") return {{0,55,lo,{100,103,116,119}}, {55,115,mid,{4,7,12,15}},
                                           {120,190,hi,{5,6,9,10}}};
    if (key=="player_exit_titan") return {{0,50,hi,{5,6,9,10}}, {55,110,mid,{4,7,12,15}},
                                          {115,180,lo,{100,103,116,119}}};
    if (key=="titan_core_ready") return {{0,55,hi,{101,102}}, {115,175,hi,{101,102}}};
    if (key=="titan_core_charge") return {{0,50,lo,{13,14,113,114}}, {50,105,mid,{9,10,109,110}},
                                          {105,165,hi,{5,6,105,106}}};
    if (key=="titan_core_active") return {{0,60,hi,{109,110,9,10}}, {60,125,hi,{8,11,108,111}},
                                          {125,195,mid,{0,3,100,103,16,19,116,119}}};
    if (key=="titan_laser") return {{0,55,mid,{101,102}}, {55,155,hi,{1,2}}, {155,200,lo,{5,6}}};
    if (key=="titan_melee") return {{0,45,mid,{12,15,104,107,108,111}}, {45,105,hi,{0,3,4,7}},
                                    {105,155,mid,{5,6,9,10,105,106}}};
    if (key=="titan_shield_start") return {{0,60,mid,{13,14}}, {60,115,hi,{8,9,10,11}}, {115,185,hi,{0,1,2,3}}};
    if (key=="titan_tactical") return {{0,45,hi,{8,108}}, {65,110,hi,{11,111}}, {135,185,mid,{8,11,108,111}}};
    if (key=="titan_flight") return {{0,75,hi,{16,19,116,119}}, {75,140,mid,{12,15,112,115}},
                                     {140,200,lo,{104,107,108,111}}};
    if (key=="titan_footstep") return {{0,65,hi,{116,117,118,119}}, {90,145,lo,{16,19}}};
    if (key=="titan_destroyed") return {{0,65,hi,{0,3,100,103}}, {70,125,mid,{5,6,105,106}},
                                        {135,200,lo,{12,15,112,115}}};
    if (key=="shield_damage") return {{0,55,hi,{4,7,8,11}}, {75,120,mid,{5,6}}};
    if (key=="titan_hit") return {{0,80,hi,{4,7,8,11}}, {80,165,mid,{104,107,108,111}}};
    if (key=="charge_railgun") return {{0,40,mid,{100,103}}, {40,80,hi,{0,3}}};
    if (key=="recoil_titan") return {{0,45,hi,{0,3,4,7}}, {45,100,mid,{100,103,104,107}}};
    if (key=="recoil_titan_rockets") return {{0,50,hi,{0,3,100,103}}, {70,110,mid,{104,105,106,107}},
                                            {110,140,lo,{108,111}}};
    return {};
}

inline Pattern map(const std::string& key, float gain, float duration, float yaw, float height) {
    if (!std::isfinite(gain) || !std::isfinite(duration) || !std::isfinite(yaw)
        || !std::isfinite(height) || gain<=0 || duration<=0) return {};
    auto result = timeline(key,gain,yaw,height);
    if (result.empty() || duration==1.f) return result;
    // Scale the complete timeline, keeping ordered, positive-length phases.
    const int original = result.back().end;
    const int count = int(result.size());
    const int total = int(std::round(std::clamp(original*duration,float(count),float(kMaxTime))));
    auto scaled = [=](int time) { return (time*total + original/2) / original; };
    int previous = 0, remaining = count;
    for (auto& t : result) {
        const int latest = total-remaining--;
        t.start = std::clamp(scaled(t.start),previous,latest);
        t.end = std::clamp(scaled(t.end),t.start+1,latest+1);
        previous = t.end;
    }
    return result;
}

inline std::string base64(const std::string& data) {
    constexpr char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    unsigned bits=0, count=0;
    for (unsigned char c : data) {
        bits = (bits<<8) | c;
        count += 8;
        while (count>=6) {
            count -= 6;
            out += alphabet[(bits>>count)&63];
        }
    }
    if (count) out += alphabet[(bits<<(6-count))&63];
    while (out.size()%4) out += '=';
    return out;
}

inline std::string message(const Pattern& pattern, const std::string& event) {
    if (event.empty() || event.size()>48 || event.find_first_not_of("abcdefghijklmnopqrstuvwxyz_0123456789") != std::string::npos) return {};
    if (pattern.empty() || pattern.front().start!=0) return {};
    if (pattern.size()>kMaxTracks && (!deathCue(event) || pattern.size()!=kVestRows)) return {};
    const int ceiling = fullStrength(event) ? kFullStrength : kEffectMax;
    int previous = 0;
    std::string tracks;
    for (const auto& t : pattern) {
        if (t.strength<kMinimumStrength || t.strength>ceiling || t.start<previous ||
            t.end<=t.start || t.end>kMaxTime || t.motors.empty() || t.motors.size()>8) return {};
        previous = t.end;
        std::string indices;
        bool used[120]{};
        for (int n : t.motors) {
            if (n<0 || (n>19 && n<100) || n>119 || used[n]) return {};
            used[n] = true;
            if (!indices.empty()) indices += ',';
            indices += std::to_string(n);
        }
        auto power = std::to_string(t.strength);
        if (!tracks.empty()) tracks += ',';
        tracks += R"({"start_time":)" + std::to_string(t.start) + R"(,"end_time":)"
            + std::to_string(t.end) + R"(,"stop_name":"","start_intensity":)" + power + R"(,"end_intensity":)" + power
            + R"(,"intensity_mode":"Const","action_type":"Shake","once":"False","interval":0,"index":[)" + indices + "]}";
    }
    // For each recipe, first motor encodes sector and row. Peak and total
    // time determine all remaining variable values. Bump revision on edits.
    std::string id = "TF2VR_" + event + "_v22_" + std::to_string(pattern.front().motors.front())
        + "_" + std::to_string(peak(pattern)) + "_" + std::to_string(previous);
    auto body = R"({"name":")" + id + R"(","uuid":")" + id + R"(","keep":"False","priority":0,"tracks":[)" + tracks + "]}";
    return R"({"Method":"play_no_registered","Body":")" + base64(body) + "\"}";
}
}
