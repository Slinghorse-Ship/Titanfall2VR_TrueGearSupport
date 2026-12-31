untyped
global function TG_Campaign

struct
{
    bool started = false
} tgServer

void function TG_Campaign()
{
#if TF2VR_TRUEGEAR
    if ( tgServer.started )
        return
    tgServer.started = true
    TG_Log( "campaign_start map=" + GetMapName() )
    AddCallback_OnPlayerKilled( TG_Killed )
    AddSoulDeathCallback( TG_Soul )
    AddClientCommandNotifyCallback( "tf2vr_store_grenade", TG_Store )
    AddClientCommandNotifyCallback( "tf2vr_draw", TG_DrawAck )
    AddClientCommandNotifyCallback( "tf2vr_pickup", TG_WorldAck )
    if ( GetMapName() == "sp_timeshift_spoke02" || GetMapName() == "sp_hub_timeshift" )
        AddCallback_OnTimeShiftAbilityUsed( TG_Windup )
    thread TG_CheckpointLoop()
#endif
}

#if TF2VR_TRUEGEAR
// A world pickup can change gun_slot too. Only accepted draw commands
// identify a body holster. Store the ticket, never just the slot mask.
void function TG_DrawAck( entity player, array<string> args )
{
    if ( args.len() != 2 || !IsValid( player ) || !IsAlive( player ) )
        return
    int ticket = args[0].tointeger()
    if ( ticket > 0 && GetConVarInt( "tf2vr_gun_ack" ) == ticket )
        SetConVarInt( "tf2vr_tg_draw_ticket", ticket )
}

void function TG_WorldAck( entity player, array<string> args )
{
    if ( args.len() != 9 || !IsValid( player ) || !IsAlive( player ) )
        return
    int ticket = args[0].tointeger()
    if ( args[2].tointeger() == 0 && ticket > 0 && GetConVarInt( "tf2vr_gun_ack" ) == ticket )
        SetConVarInt( "tf2vr_tg_pickup_ticket", ticket )
}

// Single-player only. No commands to clients or modifications to the player.
void function TG_Killed( entity victim, entity attacker, var damageInfo )
{
    if ( !IsValid( victim ) || !victim.IsPlayer() )
        return
    if ( damageInfo == null )
    {
        TG_Log( "death_unconfirmed no_damage_record" )
        return
    }
    int cause = DamageInfo_GetDamageSourceIdentifier( damageInfo )
    TG_Log( "death source=" + cause )
    TG_Play( cause == eDamageSourceId.fall ? "falling_die" : "player_killed", 1.0, 0.0, 0.0 )
}

void function TG_Soul( entity soul, var damageInfo )
{
    if ( !IsValid( soul ) || damageInfo == null )
        return
    foreach ( entity p in GetPlayerArray() )
    {
        if ( p == soul.GetBossPlayer() || p == soul.GetTitan() )
        {
            TG_Play( "titan_destroyed", 1.0, 0.0, 0.0 )
            return
        }
    }
}

void function TG_Store( entity player, array<string> args )
{
    TG_Play( "grenade_store", 1.0, 0.0, 0.0 )
}

function TG_Windup( player )
{
    TG_Play( "timeshift_charge", 1.0, 0.0, 0.0 )
}

void function TG_Jump( entity player ) { TG_Play( "player_jump", 1.0, 0.0, 0.0 ) }
void function TG_DoubleJump( entity player ) { TG_Play( "player_double_jump", 1.0, 0.0, 0.0 ) }
void function TG_Land( entity player ) { TG_Play( "player_land", 1.0, 0.0, 0.0 ) }
void function TG_Dash( entity player ) { TG_Play( "player_dodge", 1.0, 0.0, 0.0 ) }

void function TG_CheckpointLoop()
{
    entity attached = null
    bool resetting = false
    while ( true )
    {
        WaitFrame()
        array<entity> pilots = GetPlayerArray()
        if ( pilots.len() == 0 || !IsValid( pilots[0] ) )
            continue
        entity p = pilots[0]
        if ( p != attached )
        {
            attached = p
            resetting = false
            AddPlayerMovementEventCallback( p, ePlayerMovementEvents.JUMP, TG_Jump )
            AddPlayerMovementEventCallback( p, ePlayerMovementEvents.DOUBLE_JUMP, TG_DoubleJump )
            AddPlayerMovementEventCallback( p, ePlayerMovementEvents.TOUCH_GROUND, TG_Land )
            AddPlayerMovementEventCallback( p, ePlayerMovementEvents.DODGE, TG_Dash )
            TG_Log( "movement_bound" )
        }
        if ( p.p.doingQuickDeath && !resetting )
        {
            TG_Log( "reset quick_death" )
            TG_Play( "falling_die", 1.0, 0.0, 0.0 )
        }
        resetting = p.p.doingQuickDeath
    }
}
#endif
