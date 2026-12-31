::DF_NO_INDICATOR <- 8192
::DF_IMPACT <- 1
::DF_MELEE <- 2
::DF_BULLET <- 4
::DF_SHOTGUN <- 8
::DF_SHIELD_DAMAGE <- 16
::DF_EXPLOSION <- 32
::eDamageSourceId <- {fall=4}
::OFFHAND_EQUIPMENT <- 1
::OFFHAND_TITAN_CENTER <- 2
::IN_ATTACK <- 1
::ePlayerMovementEvents <- {JUMP=1,DOUBLE_JUMP=2,DODGE=3,TOUCH_GROUND=4}
::history <- []
::measure <- false
::moves <- {}
::rangeToPilot <- 100.0
::notes <- []
::clock <- 0.0
::steps <- []
::vars <- {}
::replay <- false
::viewTarget <- null
::frameInterval <- 0.1
::hand <- 1
::multi <- false
::damageBindings <- 0
::killBindings <- 0
function TG_Play(key,level,yaw,row) {
    assert(level>0 && level<=1)
    history.append(key)
    if (measure) print("cue "+key+" "+level+" "+yaw+" "+row+"\n")
}
::xrStates <- []
function TG_SetOpenXR(value) {xrStates.append(value)}
function TG_Log(note) { notes.append(note) }
function IsValid(obj) { return obj!=null && (!("gone" in obj) || !obj.gone) }
function IsAlive(obj) { return obj.alive }
function GetLocalViewPlayer() { return viewTarget==null ? pilot : viewTarget }
function GetLocalClientPlayer() { return pilot }
function GetPlayerArray() { return [pilot] }
function IsWatchingKillReplay() { return replay }
function IsWatchingSpecReplay() { return false }
function IsMultiplayer() {return multi}
function Time() { return clock }
function GetMapName() { return multi ? "mp_angel_city" : "sp_hub_timeshift" }
function MockFrame() {
    if (!steps.len()) return false
    clock+=frameInterval
    local f=steps.remove(0)
    f()
    return true
}
function AddPlayerMovementEventCallback(p,id,f) { moves[id]<-f }
function TF2VR_WeaponHand() {return hand}
function GetConVarInt(k) {return k in vars ? vars[k] : 0}
function VectorToAngles(v) {return {y=90}}
function Distance(a,b) {return rangeToPilot}
function DamageInfo_GetDamageSourceIdentifier(info) {return info}
function IsCoreChargeAvailable(p,soul) {return soul.ready}
function SoulTitanCore_GetExpireTime(soul) {return soul.expires}
class Vec {
    x=0.0
    y=0.0
    z=0.0
    constructor(a=0,b=0,c=0) {x=a;y=b;z=c}
    function _sub(v) {return Vec(x-v.x,y-v.y,z-v.z)}
}
class Gun {
    id=""
    ammo=14
    gate=0.0
    charge=0.0
    ads=false
    constructor(name) {id=name}
    function GetWeaponClassName() {return id}
    function GetWeaponPrimaryClipCount() {return ammo}
    function GetNextAttackAllowedTime() {return gate}
    function GetWeaponChargeFraction() {return charge}
    function IsWeaponInAds() {return ads}
}
class Pilot {
    titan=false
    attack=false
    alive=true
    gun=null
    pos=null
    vel=null
    ground=true
    sliding=false
    crouched=false
    wall=false
    line=false
    ledge=false
    strike=false
    phase=false
    execution=false
    doubleJump=false
    hanging=false
    dodging=false
    function IsDoubleJumping(){return doubleJump}
    function IsWallHanging(){return hanging}
    function IsPhaseShifted(){return phase}
    function ContextAction_IsMeleeExecution(){return execution}
    function IsDodging(){return dodging}
    hp=90
    shield=50
    cycle=0.0
    team=1
    p=null
    soul=null
    core=null
    gear=null
    pet=null
    power=100.0
    function GetPetTitan(){return pet}
    function GetDodgePower(){return power}
    constructor() {
        p={doingQuickDeath=false}
        soul={ready=false,expires=0,doomed=false,IsDoomed=function(){return this.doomed},GetShieldHealth=function(){return pilot.shield},GetTitan=function(){return pilot},GetBossPlayer=function(){return pilot}}
        core=Gun("core")
        gear=[]
        pos=Vec()
        vel=Vec()
    }
    function IsTitan(){return titan}
    function IsPlayer(){return true}
    function IsInputCommandHeld(key){return attack}
    function GetHealth(){return hp}
    function GetMaxHealth(){return 100}
    function GetShieldHealth(){return shield}
    function GetOrigin(){return pos}
    function CameraPosition(){return pos}
    function EyeAngles(){return Vec()}
    function GetVelocity(){return vel}
    function IsOnGround(){return ground}
    function IsSliding(){assert(!titan);return sliding}
    function IsCrouched(){return crouched}
    function IsWallRunning(){return wall}
    function IsZiplining(){return line}
    function IsTraversing(){return ledge}
    function GetCycle(){return cycle}
    function GetTeam(){return team}
    function GetActiveWeapon(){return gun}
    function GetTitanSoul(){return soul}
    function PlayerMelee_IsAttackActive(){return strike}
    function GetOffhandWeapon(k){return k==1?core:(gear.len()?gear[0]:null)}
    function GetOffhandWeapons(){return gear}
}
::bound <- {}
function AddCallback_OnPlayerKilled(f) {killBindings++;bound.kill<-f}
function AddSoulDeathCallback(f) {bound.soul<-f}
function AddClientCommandNotifyCallback(k,f) {bound[k]<-f}
function AddCallback_OnTimeShiftAbilityUsed(f) {bound.windup<-f}
function AddLocalPlayerTookDamageCallback(id,f) {damageBindings++;bound[id]<-f}
function AddCreateCallback(k,f) {bound[k]<-f}
::pilot <- Pilot()
TG_Observe()
TG_Campaign()
TG_Observe()
TG_Campaign()
assert(damageBindings==513 && killBindings==1)
assert(bound.len()==521 && bound[-1]==TG_Damage && bound[511]==TG_Damage)
assert(bound.windup==TG_Windup && bound.kill==TG_Killed && bound.npc_titan==TG_WatchTitan)
foreach (amt in [0.0,1.0]) foreach (t in [true,false]) foreach (cause in [4,7]) {
    for(local bits=0;bits<64;bits++) {
        local body=amt>0 && !t && cause!=4 && bits>0 && bits<16
        assert((TG_ClassifyDamage(amt,bits,cause,t)=="body_hit")==body)
    }
}
foreach (f in [0,1,16,32]) TG_Damage(5,Vec(0,1,0),f,7,pilot)
pilot.titan=true
TG_Damage(5,Vec(0,1,0),1,7,null)
pilot.titan=false
local n=history.len()
replay=true
TG_Damage(5,Vec(0,1,0),1,7,null)
TG_Killed(pilot,null,null)
TG_Soul(pilot.soul,null)
assert(history.len()==n)
replay=false
TG_Killed(pilot,null,7)
assert(history.top()=="player_killed")
TG_Killed(pilot,null,4)
assert(history.top()=="falling_die")
TG_Soul(pilot.soul,7)
TG_Windup(pilot)
TG_Store(pilot,[])
n=history.len()
steps=[function(){},function(){pilot.p.doingQuickDeath=true},function(){}]
TG_CheckpointLoop()
assert(history.len()==n+1 && history.top()=="falling_die")
TG_Dash(pilot)
steps=[
    function(){},
    function(){pilot.vel=Vec(0,0,290);pilot.ground=false},
    function(){pilot.vel=Vec(0,0,-230)},
    function(){pilot.ground=true;pilot.vel=Vec()},
    function(){pilot.sliding=true},
    function(){pilot.sliding=false;pilot.wall=true},
    function(){pilot.wall=false;pilot.ledge=true;pilot.hp=21;pilot.shield=30},
    function(){pilot.line=true;pilot.hp=75;pilot.pos=Vec(3100)},
    function(){pilot.titan=true;pilot.vel=Vec(210)},
    function(){pilot.cycle=0.7;pilot.gun=Gun("mp_titancore_laser_cannon");pilot.strike=true},
    function(){pilot.core.charge=0.55;pilot.soul.ready=true;pilot.gun=Gun("mp_titanweapon_flightcore_rockets")},
    function(){pilot.soul.expires=99;pilot.gear=[Gun("phase_dash"),Gun("mp_titanweapon_vortex_shield"),Gun("mp_titanweapon_shoulder_rockets"),Gun("unmapped")]},
    function(){foreach (w in pilot.gear) w.ammo--},
    function(){pilot.titan=false;pilot.gun=null}
]
TG_Monitor()
assert(notes.find("ability unmapped mapped=")!=null)
::npc <- Pilot()
npc.team=2
npc.vel=Vec(240)
steps=[function(){},function(){npc.cycle=0.6},function(){npc.ground=false;npc.vel=Vec(0,0,-800)},function(){},function(){npc.ground=true;npc.vel=Vec()}]
TG_Nearby(npc)
foreach(side in ["l","r"]) {
    local state={}
    vars={}
    TG_Inventory(state,side,0)
    foreach(key in ["grenade_ack","gun_ack","projectile_ticket","reload_magazine_out","reload_rounds","reload_ejections"])
        vars["tf2vr_"+key]<-1
    TG_Inventory(state,side,0.1)
    vars.tf2vr_gun_slot<-1
    vars.tf2vr_gun_ack=2
    TG_Inventory(state,side,0.2)
    foreach(id in ["car","shotgun","wingman","g2","defender"]) {
        local w=Gun("mp_weapon_"+id)
        TG_Weapon(state,pilot,w,side,1)
        if(id=="defender") {
            pilot.attack=true
            w.charge=0.2
            TG_Weapon(state,pilot,w,side,2)
            assert(history.top()=="charge_rifle_"+side)
            pilot.attack=false
            w.charge=0
            n=history.len()
            TG_Weapon(state,pilot,w,side,2.1)
            assert(history.len()==n)
        }
        w.ammo--
        TG_Weapon(state,pilot,w,side,3)
        w.ammo++
        TG_Weapon(state,pilot,w,side,4)
        assert(history.top()=="reload_magazine_in_"+side)
    }
}
local rail=Gun("mp_titanweapon_sniper")
rail.ads=true
rail.charge=0.6
pilot.titan=true
local cache={}
TG_Weapon(cache,pilot,rail,"r",0)
assert(history.top()=="charge_railgun")
rail.ammo--
TG_Weapon(cache,pilot,rail,"r",1)
assert(history.top()=="titan_rail_shot")
foreach (event in history) print(event+"\n")
print("verified\n")
