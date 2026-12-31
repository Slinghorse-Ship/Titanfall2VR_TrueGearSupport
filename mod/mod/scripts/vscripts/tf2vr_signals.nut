untyped
global function TG_Observe

struct
{
    bool started = false
    entity victim
    bool fall = false
    float damageAt = -1.0
} tgClient

void function TG_Observe()
{
#if TF2VR_TRUEGEAR
    if ( tgClient.started )
        return
    tgClient.started = true
    TG_Log( "client_start map=" + GetMapName() )
    for ( int id = -1; id < 512; id++ )
        AddLocalPlayerTookDamageCallback( id, TG_Damage )
    AddCreateCallback( "npc_titan", TG_WatchTitan )
    AddCreateCallback( "grenade", TG_WatchGrenade )
    thread TG_Monitor()
#else
    printt( "TrueGear Support plugin missing" )
#endif
}

#if TF2VR_TRUEGEAR
entity function TG_Local()
{
    entity p = GetLocalClientPlayer()
    if ( !IsValid( p ) || GetLocalViewPlayer() != p || IsWatchingKillReplay() || IsWatchingSpecReplay() )
        return null
    return p
}

void function TG_Cue( string key )
{
    TG_Play( key, 1.0, 0.0, 0.0 )
}

float function TG_Direction( entity p, vector origin )
{
    vector delta = origin - p.CameraPosition()
    if ( delta.x * delta.x + delta.y * delta.y < 1.0 )
        return 0.0
    return VectorToAngles( delta ).y - p.EyeAngles().y
}

string function TG_ClassifyDamage( float amount, int flags, int cause, bool titan )
{
    if ( amount <= 0.0 )
        return ""
    if ( ( flags & DF_EXPLOSION ) != 0 )
        return "explosion"
    if ( ( flags & DF_SHIELD_DAMAGE ) != 0 )
        return "shield_damage"
    if ( titan )
        return "titan_hit"
    if ( cause != eDamageSourceId.fall && ( flags & ( DF_IMPACT | DF_MELEE | DF_BULLET | DF_SHOTGUN ) ) != 0 )
        return "body_hit"
    return "impact"
}

void function TG_Damage( float amount, vector origin, int flags, int cause, entity attacker )
{
    entity p = TG_Local()
    if ( p == null )
        return
    if ( amount > 0.0 && !IsMultiplayer() )
    {
        tgClient.victim = p
        tgClient.fall = cause == eDamageSourceId.fall
        tgClient.damageAt = Time()
    }
    string kind = TG_ClassifyDamage( amount, flags, cause, p.IsTitan() )
    TG_Log( "damage source=" + cause + " flags=" + flags + " amount=" + amount )
    if ( kind == "impact" && ( flags & DF_NO_INDICATOR ) != 0 )
        kind = "combat_damage_taken_nondirectional"
    if ( kind != "" )
        TG_Play( kind, 1.0, TG_Direction( p, origin ), 0.0 )
}

// Each monitor owns its state. Missing frames, replays and changing the
// local entity reset the baseline instead of replaying counter differences.
function TG_Changed( state, key, value )
{
    if ( !(key in state) )
    {
        state[key] <- value
        return false
    }
    if ( state[key] == value )
        return false
    state[key] = value
    return true
}

function TG_Due( state, key, now, spacing )
{
    if ( key in state && now < state[key] )
        return false
    state[key] <- now + spacing
    return true
}

function TG_Rising( state, key, n )
{
    if ( !(key in state) )
    {
        state[key] <- n
        return false
    }
    local old = state[key]
    if ( n == old )
        return false
    state[key] = n
    TG_Log( "counter " + key + " from=" + old + " to=" + n )
    return n > old
}

void function TG_Inventory( var s, string side, float now )
{
    if ( TG_Rising( s, "draw", GetConVarInt( "tf2vr_gun_ack" ) ) )
    {
        local slot = GetConVarInt( "tf2vr_gun_slot" )
        if ( IsMultiplayer() || ( GetConVarInt( "tf2vr_tg_draw_ticket" ) != GetConVarInt( "tf2vr_gun_ack" ) && GetConVarInt( "tf2vr_tg_pickup_ticket" ) != GetConVarInt( "tf2vr_gun_ack" ) ) )
            TG_Cue( (slot == 0 ? "draw_primary_" : "draw_secondary_") + side )
    }
    if ( TG_Rising( s, "take", GetConVarInt( "tf2vr_grenade_ack" ) ) )
        TG_Cue( "grenade_take" )
    if ( TG_Rising( s, "throw_ticket", GetConVarInt( "tf2vr_projectile_ticket" ) ) )
        TG_Cue( "grenade_throw" )
    s.magRemoved <- TG_Rising( s, "release", GetConVarInt( "tf2vr_reload_magazine_out" ) )
    if ( s.magRemoved )
        TG_Cue( "reload_magazine_out_" + side )
    TG_Rising( s, "ejections", GetConVarInt( "tf2vr_reload_ejections" ) )
    if ( TG_Rising( s, "rack", GetConVarInt( "tf2vr_reload_rounds" ) ) )
    {
        s.rackTime <- now
        TG_Cue( "reload_rack_" + side )
    }
}

string function TG_Kick( string id )
{
    if ( id.find( "shotgun" ) != null || id == "mp_weapon_mastiff" )
        return "recoil_shotgun_"
    if ( id == "mp_weapon_dmr" || id == "mp_weapon_doubletake" || id.find( "sniper" ) != null )
        return "recoil_sniper_"
    if ( id == "mp_weapon_car" || id == "mp_weapon_r97" || id.find( "smg" ) != null )
        return "recoil_smg_"
    if ( id == "mp_weapon_lmg" || id == "mp_weapon_esaw" || id == "mp_weapon_lstar" )
        return "recoil_lmg_"
    if ( id == "mp_weapon_defender" || id == "mp_weapon_mgl" || id == "mp_weapon_pulse_lmg"
         || id == "mp_weapon_rocket_launcher" )
        return "recoil_antititan_"
    if ( id == "mp_weapon_epg" || id == "mp_weapon_softball" )
        return "recoil_special_"
    if ( id == "mp_weapon_autopistol" || id.find( "rspn101" ) != null
         || id == "mp_weapon_vinson" || id == "mp_weapon_hemlok" )
        return "recoil_automatic_"
    if ( id.find( "pistol" ) != null || id.find( "wingman" ) != null )
        return "recoil_pistol_"
    if ( id == "mp_weapon_smr" || id.find( "launcher" ) != null )
        return "recoil_heavy_"
    return "recoil_rifle_"
}

void function TG_Weapon( var s, entity p, entity weapon, string side, float now )
{
    if ( !IsValid( weapon ) )
    {
        s.gun <- null
        return
    }
    string id = weapon.GetWeaponClassName()
    local ammo = weapon.GetWeaponPrimaryClipCount()
    local gate = weapon.GetNextAttackAllowedTime()
    local titan = p.IsTitan()
    if ( !("gun" in s) || s.gun != weapon )
    {
        s.gun <- weapon
        s.ammo <- ammo
        s.gate <- gate
        s.loading <- false
        TG_Log( "weapon " + id + " side=" + side + " clip=" + ammo )
    }
    local spent = s.ammo - ammo
    local advanced = gate > s.gate + 0.001 && gate > now
    s.ammo = ammo
    s.gate = gate
    if ( spent != 0 )
        TG_Log( "ammo " + id + " spent=" + spent )
    if ( id.find( "mp_titancore_" ) == 0 || id.find( "mp_titanability_" ) == 0 )
        return
    // An active offhand can also be reported as the current weapon.
    if ( titan && (id == "mp_titanweapon_flightcore_rockets" || ("abilityActive" in s && s.abilityActive == weapon)) )
        return
    // Removing a magazine can zero its clip. A new attack gate still
    // counts as a shot even when both signals arrive on the same frame.
    if ( !titan && "magRemoved" in s && s.magRemoved && ammo == 0 && !advanced )
        return
    if ( !titan && id.find( "mp_weapon_" ) != 0 )
        return
    if ( !titan && spent < 0 && id != "mp_weapon_lstar" )
        TG_Cue( "reload_magazine_in_" + side )
    local rail = id == "mp_titanweapon_sniper"
    local chargingGun = rail || id == "mp_weapon_defender"
    local shot = spent > 0
    if ( chargingGun )
    {
        float fraction = weapon.GetWeaponChargeFraction()
        local held = rail ? weapon.IsWeaponInAds() : p.IsInputCommandHeld( IN_ATTACK )
        shot = shot || (s.loading && advanced && p.IsInputCommandHeld( IN_ATTACK ))
        if ( !shot && held && fraction > 0.0 && TG_Due( s, "chargeAt", now, 0.10 ) )
            TG_Play( rail ? "charge_railgun" : "charge_rifle_" + side, fraction, 0.0, 0.0 )
        s.loading = held && fraction > 0.0
    }
    else if ( (id == "mp_weapon_lstar" || titan) && advanced && p.IsInputCommandHeld( IN_ATTACK ) )
        shot = true
    if ( !shot || ("rackTime" in s && now - s.rackTime < 0.12) )
        return
    if ( titan )
    {
        if ( rail )
            TG_Cue( "titan_rail_shot" )
        else if ( id.find( "mp_titanweapon_predator_cannon" ) == 0 )
            TG_Cue( "titan_predator" )
        else if ( id.find( "mp_titanweapon_meteor" ) == 0 )
            TG_Cue( "titan_thermite" )
        else if ( id == "mp_titanweapon_leadwall" )
            TG_Cue( "titan_leadwall" )
        else if ( id == "mp_titanweapon_particle_accelerator" )
            TG_Cue( "titan_splitter" )
        else
            TG_Cue( "recoil_titan" )
    }
    else
        TG_Cue( TG_Kick( id ) + side )
}

string function TG_Ability( string id, bool center )
{
    // These are activations, not inferred impacts or blocks.
    if ( id.find( "vortex_shield" ) != null )
        return "shield_vortex"
    if ( id == "mp_titanability_particle_wall" )
        return "shield_wall"
    if ( id == "mp_titanability_gun_shield" )
        return "shield_gun"
    if ( id == "mp_titanweapon_heat_shield" )
        return "shield_heat"
    if ( id == "mp_titanability_basic_block" )
        return "shield_sword"
    if ( id.find( "mp_titanability_" ) == 0 && id.find( "_shield" ) != null )
        return "titan_shield_start"
    if ( id == "mp_titanweapon_shoulder_rockets" || id == "mp_titanweapon_homing_rockets"
         || id == "mp_titanweapon_salvo_rockets" || id == "mp_titanweapon_dumbfire_rockets" )
        return "recoil_titan_rockets"
    return center ? "titan_tactical" : ""
}

void function TG_Titan( var s, entity p, entity active, float now )
{
    entity soul = p.GetTitanSoul()
    if ( IsValid( soul ) )
    {
        local ready = IsCoreChargeAvailable( p, soul )
        if ( TG_Changed( s, "ready", ready ) && ready )
            TG_Cue( "titan_core_ready" )
        local firing = SoulTitanCore_GetExpireTime( soul ) > now
        if ( TG_Changed( s, "core", firing ) )
            TG_Cue( firing ? "titan_core_active" : "titan_core_end" )
        local doomed = soul.IsDoomed()
        if ( TG_Changed( s, "doomed", doomed ) && doomed )
            TG_Cue( "titan_doomed" )
    }
    entity core = p.GetOffhandWeapon( OFFHAND_EQUIPMENT )
    if ( IsValid( core ) )
    {
        float charge = core.GetWeaponChargeFraction()
        if ( charge > 0.0 && charge < 1.0 && TG_Due( s, "coreAt", now, 0.20 ) )
            TG_Play( "titan_core_charge", charge, 0.0, 0.0 )
    }
    if ( IsValid( active ) )
    {
        local name = active.GetWeaponClassName()
        if ( name == "mp_titanweapon_flightcore_rockets" && TG_Due( s, "flightAt", now, 0.30 ) )
            TG_Cue( "titan_flight" )
        if ( name == "mp_titancore_laser_cannon" && TG_Due( s, "laserAt", now, 0.24 ) )
            TG_Cue( "titan_laser" )
    }
    local striking = p.PlayerMelee_IsAttackActive()
    if ( TG_Changed( s, "melee", striking ) && striking )
        TG_Cue( "titan_melee" )
    s.abilityActive <- null
    entity center = p.GetOffhandWeapon( OFFHAND_TITAN_CENTER )
    foreach ( entity offhand in p.GetOffhandWeapons() )
    {
        if ( !IsValid( offhand ) )
            continue
        string id = offhand.GetWeaponClassName()
        local clip = offhand.GetWeaponPrimaryClipCount()
        local next = offhand.GetNextAttackAllowedTime()
        local selected = offhand == active
        string cue = TG_Ability( id, offhand == center )
        if ( selected && cue != "" )
            s.abilityActive = offhand
        if ( !(id in s) || s[id].weapon != offhand )
        {
            s[id] <- {weapon=offhand, ammo=clip, gate=next, selected=selected}
            TG_Log( "equipment " + id + " mapped=" + cue )
            continue
        }
        local prev = s[id]
        local use = (selected && !prev.selected) || clip < prev.ammo || (next > now && prev.gate <= now)
        prev.ammo = clip
        prev.gate = next
        prev.selected = selected
        if ( use && TG_Due( prev, "useAt", now, 0.20 ) )
        {
            TG_Log( "ability " + id + " mapped=" + cue )
            if ( cue != "" )
                TG_Cue( cue )
        }
    }
}

function TG_Stride( s, actor, v, now )
{
    local phase = actor.GetCycle() >= 0.5
    local edge = TG_Changed( s, "stride", phase )
    return edge && v.x*v.x + v.y*v.y > 8100.0 && actor.IsOnGround() && TG_Due( s, "stepAt", now, 0.22 )
}

function TG_Motion( s, p, now )
{
    local v = p.GetVelocity()
    local pos = p.GetOrigin()
    local ground = p.IsOnGround()
    local wall = p.IsWallRunning()
    local rope = p.IsZiplining()
    local ledge = p.IsTraversing()
    local airborneJump = !p.IsTitan() && p.IsDoubleJumping()
    if ( TG_Changed( s, "doubleJumping", airborneJump ) && airborneJump )
        TG_Cue( "player_double_jump" )
    local hanging = !p.IsTitan() && p.IsWallHanging()
    if ( TG_Changed( s, "hanging", hanging ) && hanging )
        TG_Cue( "player_wall_hang" )
    local phased = p.IsPhaseShifted()
    if ( TG_Changed( s, "phased", phased ) )
        TG_Cue( phased ? "player_phase_in" : "player_phase_out" )
    local executing = p.ContextAction_IsMeleeExecution()
    if ( TG_Changed( s, "executing", executing ) && executing )
        TG_Cue( "player_execution" )
    local striking = !p.IsTitan() && p.PlayerMelee_IsAttackActive()
    if ( TG_Changed( s, "pilotStrike", striking ) && striking && !executing )
        TG_Cue( "player_melee" )
    local dodging = p.IsDodging()
    if ( TG_Changed( s, "dodging", dodging ) && dodging )
        TG_Cue( "player_dodge" )
    // A slide can start on the landing frame. Arm only on a fresh transition
    // and consume it once, even if ground contact flickers on a slope.
    local pilotSliding = !p.IsTitan() && p.IsSliding()
    if ( TG_Changed( s, "sliding", pilotSliding ) )
    {
        s.slidePending <- pilotSliding && !wall && !rope && !ledge
        TG_Log( pilotSliding ? "slide start" : "slide end" )
    }
    if ( "slidePending" in s && s.slidePending && ground )
    {
        s.slidePending = false
        if ( !wall && !rope && !ledge && TG_Due( s, "slideAt", now, 0.20 ) )
            TG_Cue( "player_slide" )
    }
    if ( TG_Changed( s, "wall", wall ) )
        TG_Cue( wall ? "begin_wallrun" : "end_wallrun" )
    if ( TG_Changed( s, "line", rope ) && rope )
        TG_Cue( "zipline" )
    if ( TG_Changed( s, "mantle", ledge ) && ledge )
        TG_Cue( "player_mantle" )
    if ( "vz" in s )
    {
        local delta = pos - s.pos
        if ( s.timeMap && (delta.x*delta.x + delta.y*delta.y + delta.z*delta.z) > 4000000.0 )
        {
            TG_Log( "displacement time_map" )
            if ( s.vz > -600.0 )
                TG_Cue( "timeshift" )
        }
        else if ( !p.IsTitan() && !ledge && !rope && !wall )
        {
            if ( !ground && s.ground && !airborneJump && !hanging && v.z > 130.0 && v.z - s.vz > 110.0 && TG_Due( s, "jumpAt", now, 0.14 ) )
                TG_Cue( "player_jump" )
            if ( ground && !s.ground && s.vz < -90.0 )
                TG_Cue( "player_land" )
        }
    }
    if ( p.IsTitan() && TG_Stride( s, p, v, now ) )
        TG_Cue( "titan_footstep" )
    s.vz <- v.z
    s.ground <- ground
    s.pos <- pos
}

function TG_Vitals( s, p, now )
{
    local hp = p.GetHealth()
    local shield = p.GetShieldHealth()
    if ( p.IsTitan() )
    {
        local soul = p.GetTitanSoul()
        if ( IsValid( soul ) )
            shield = soul.GetShieldHealth()
        if ( TG_Changed( s, "shieldSource", soul ) )
            s.shield <- shield
    }
    if ( "hp" in s && hp != s.hp )
    {
        TG_Log( "health from=" + s.hp + " to=" + hp )
        if ( hp > s.hp && TG_Due( s, "healAt", now, 1.6 ) )
            TG_Cue( "healing" )
    }
    if ( "shield" in s && shield < s.shield )
    {
        TG_Log( "shield from=" + s.shield + " to=" + shield )
        TG_Cue( shield <= 0 ? "shield_broken" : "shield_damage" )
    }
    else if ( "shield" in s && s.shield <= 0 && shield > 0 )
        TG_Cue( "shield_restored" )
    if ( hp > 0 && hp * 3 <= p.GetMaxHealth() && TG_Due( s, "beatAt", now, 0.82 ) )
        TG_Cue( "heartbeat" )
    s.hp <- hp
    s.shield <- shield
}

// Restoring a checkpoint can skip the server's MapSpawn callback.
// Only use observations of this local player in a continuous live view.
void function TG_Death( var state, entity pilot, bool online, float now )
{
    if ( now < state.last || now - state.last > 0.5 )
    {
        TG_Log( "death_skipped stale_frame" )
        return
    }
    if ( state.titan && pilot.IsTitan() && pilot.GetHealth() <= 0 )
    {
        TG_Cue( "titan_destroyed" )
        return
    }
    if ( online )
    {
        TG_Cue( "player_killed" )
        return
    }
    float age = now - tgClient.damageAt
    bool fall = tgClient.victim == pilot && tgClient.fall && age >= 0.0 && age <= 0.2
    TG_Log( "campaign_death fall=" + fall + " damage_age=" + age )
    TG_Cue( fall ? "falling_die" : "player_killed" )
}

void function TG_CampaignFrame( var s, entity p )
{
    if ( p.IsTitan() )
    {
        // Dash consumes a discrete chunk. A regeneration tick, initial
        // sample or change of Titan must not produce a dodge.
        entity soul = p.GetTitanSoul()
        float power = p.GetDodgePower()
        if ( IsValid( soul ) && "dashSoul" in s && soul == s.dashSoul && s.power - power >= 10.0 )
            TG_Cue( "player_dodge" )
        s.dashSoul <- soul
        s.power <- power
        return
    }

    // A missing or transferred entity alone is not evidence of a loss.
    entity pet = p.GetPetTitan()
    if ( IsValid( pet ) && "pet" in s && pet == s.pet && s.petAlive && !IsAlive( pet ) && pet.GetHealth() <= 0 )
        TG_Cue( "titan_destroyed" )
    s.pet <- pet
    s.petAlive <- IsValid( pet ) && IsAlive( pet )

    if ( !s.timeMap )
        return
    foreach ( entity item in p.GetOffhandWeapons() )
    {
        if ( !IsValid( item ) || item.GetWeaponClassName() != "mp_ability_timeshift" )
            continue
        float fraction = item.GetWeaponChargeFraction()
        int clip = item.GetWeaponPrimaryClipCount()
        if ( "shiftItem" in s && item == s.shiftItem && !s.charging && (fraction > 0.0 || clip < s.shiftClip) )
            TG_Cue( "timeshift_charge" )
        s.shiftItem <- item
        s.charging <- fraction > 0.0
        s.shiftClip <- clip
        return
    }
    s.shiftItem <- null
}

void function TG_Monitor()
{
    local state = null
    local mapName = GetMapName()
    local timeline = mapName == "sp_hub_timeshift" || mapName == "sp_timeshift_spoke02"
    bool online = IsMultiplayer()
    local xrEnabled = GetConVarInt( "tf2vr_truegear_openxr" )
    TG_SetOpenXR( xrEnabled != 0 ? "on" : "off" )
    while ( true )
    {
        WaitFrame()
        local requested = GetConVarInt( "tf2vr_truegear_openxr" )
        if ( requested != xrEnabled )
        {
            xrEnabled = requested
            TG_SetOpenXR( xrEnabled != 0 ? "on" : "off" )
        }
        entity pilot = TG_Local()
        if ( pilot == null || !IsAlive( pilot ) )
        {
            if ( state != null )
            {
                TG_Log( pilot == null ? "view_lost" : "not_alive" )
                if ( pilot != null && state.pilot == pilot )
                    TG_Death( state, pilot, online, Time() )
                state = null
            }
            tgClient.victim = null
            continue
        }
        float now = Time()
        local titan = pilot.IsTitan()
        if ( state == null || state.pilot != pilot || state.titan != titan || now - state.last > 0.5 || now < state.last )
        {
            if ( state == null || state.pilot != pilot )
                TG_Cue( "player_spawned" )
            else if ( state.titan != titan )
                TG_Cue( titan ? "player_enter_titan" : "player_exit_titan" )
            tgClient.victim = null
            TG_Log( "baseline titan=" + titan )
            state = { pilot=pilot, titan=titan, last=now, timeMap=timeline }
        }
        state.last = now
        string side = TF2VR_WeaponHand() == 0 ? "l" : "r"
        entity weapon = pilot.GetActiveWeapon()
        if ( !online )
            TG_CampaignFrame( state, pilot )
        TG_Vitals( state, pilot, now )
        TG_Motion( state, pilot, now )
        if ( !titan )
            TG_Inventory( state, side, now )
        else
            TG_Titan( state, pilot, weapon, now )
        TG_Weapon( state, pilot, weapon, side, now )
    }
}

void function TG_WatchTitan( entity npc )
{
    thread TG_Nearby( npc )
}

void function TG_Nearby( entity npc )
{
    local gait = {}
    local falling = -1.0
    local lastFrame = -1.0
    entity viewer = null
    while ( IsValid( npc ) )
    {
        WaitFrame()
        if ( !IsValid( npc ) || !IsAlive( npc ) )
            return
        entity p = TG_Local()
        float now = Time()
        if ( p == null || !IsAlive( p ) )
        {
            viewer = null
            continue
        }
        if ( viewer != p || now < lastFrame || now - lastFrame > 0.5 )
        {
            falling = -1.0
            gait = {}
            viewer = p
        }
        lastFrame = now
        vector origin = npc.GetOrigin()
        float distance = Distance( origin, p.GetOrigin() )
        local v = npc.GetVelocity()
        // Slowing down in the air is not a landing. Require ground contact
        // after a continuous descent and rebase the stride on touchdown.
        if ( npc.IsOnGround() && falling >= 0.0 )
        {
            if ( now - falling > 0.12 && distance < 3600.0 )
                TG_Play( "titanfall", 1.0 - distance/4500.0, TG_Direction( p, origin ), -0.5 )
            falling = -1.0
            gait = {}
        }
        else if ( v.z > 0.0 )
            falling = -1.0
        else if ( !npc.IsOnGround() && v.z < -620.0 && falling < 0.0 )
            falling = now
        if ( npc.GetTeam() != p.GetTeam() && distance < 1800.0 && TG_Stride( gait, npc, v, now ) )
        {
            TG_Log( "enemy_step range=" + distance )
            TG_Play( "enemy_footstep", 1.0 - distance/2250.0, TG_Direction( p, origin ), -0.5 )
        }
    }
}

void function TG_WatchGrenade( entity grenade )
{
    if ( IsValid( grenade ) )
        thread TG_Blast( grenade )
}

void function TG_Blast( entity grenade )
{
    local id = grenade.ProjectileGetWeaponClassName()
    local born = Time()
    vector end = grenade.GetOrigin()
    while ( IsValid( grenade ) )
    {
        end = grenade.GetOrigin()
        WaitFrame()
    }
    entity p = TG_Local()
    if ( p == null || !IsAlive( p ) )
        return
    float dist = Distance( end, p.GetOrigin() )
    TG_Log( "projectile_end " + id + " range=" + dist )
    if ( dist < 900.0 && Time() - born > 0.12 && (id.find( "frag" ) != null || id.find( "satchel" ) != null) )
        TG_Play( "explosion", 1.0 - dist/1100.0, TG_Direction( p, end ), 0.0 )
}
#endif
