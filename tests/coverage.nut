// Observe actual script output. Check exact sequences, including unwanted
// side effects. Every mode runs in a fresh VM with a local dummy player.
multi = mode=="multiplayer"
measure=true
TG_Observe()
if (mode=="map") TG_Campaign()
function idle() {}
function expect(want) {
    local ok=history.len()==want.len()
    if (ok) foreach(i,event in want) if(history[i]!=event) ok=false
    if (!ok) {
        print("expected ")
        foreach(e in want) print(e+" ")
        print("got ")
        foreach(e in history) print(e+" ")
        print("\n")
        throw "unexpected effects"
    }
    history.clear()
}
function fresh(titan=false) {
    ::pilot=Pilot()
    pilot.titan=titan
    vars={}
    history.clear()
}
function monitor(frames,want) {
    steps=frames
    TG_Monitor()
    assert(history.remove(0)=="player_spawned")
    expect(want)
}
function shoot() {pilot.gun.ammo--}
function thrust() {pilot.ground=false;pilot.vel=Vec(40,0,250)}
function descend() {pilot.vel=Vec(40,0,-250)}
function land() {pilot.ground=true;pilot.vel=Vec()}
function dieNow() {pilot.hp=0;pilot.alive=false}

fresh()
monitor([idle,thrust,descend,land,function(){pilot.sliding=true},idle,idle],
        ["player_jump","player_land","player_slide"])
fresh()
monitor([idle,function(){pilot.wall=true},idle,function(){pilot.wall=false},
         function(){pilot.ledge=true},function(){pilot.ledge=false;pilot.line=true},idle],
        ["begin_wallrun","end_wallrun","player_mantle","zipline"])
fresh()
monitor([idle,function(){pilot.hp=15},idle,idle,idle,idle,idle,idle,idle,idle,idle,
         function(){pilot.hp=70},function(){pilot.hp=90;pilot.shield--}],
        ["heartbeat","heartbeat","healing","shield_damage"])
fresh()
monitor([idle,function(){pilot.titan=true},function(){pilot.titan=false},dieNow,idle],
        ["player_enter_titan","player_exit_titan","player_killed"])
fresh()
monitor([idle,function(){pilot.pos=Vec(3000)}],multi?[]:["timeshift"])
fresh()
pilot.gear=[Gun("mp_ability_timeshift")]
monitor([idle,function(){pilot.gear[0].charge=0.3},idle],multi?[]:["timeshift_charge"])
fresh()
foreach(flag in [DF_BULLET,DF_EXPLOSION,DF_SHIELD_DAMAGE,0]) bound[7](5,Vec(),flag,7,null)
pilot.titan=true
bound[7](5,Vec(),DF_BULLET,7,null)
expect(["body_hit","explosion","shield_damage","impact","titan_hit"])
fresh()
monitor([idle,function(){bound[4](10,Vec(),DF_IMPACT,4,null);dieNow()},idle],
        ["impact",multi?"player_killed":"falling_die"])
if (mode=="map") {
    fresh()
    steps=[idle,idle]
    TG_CheckpointLoop()
    foreach(id in [1,2,3,4]) moves[id](pilot)
    bound.tf2vr_store_grenade(pilot,[])
    bound.windup(pilot)
    bound.kill(pilot,null,4)
    bound.soul(pilot.soul,7)
    expect(["player_jump","player_double_jump","player_dodge","player_land","grenade_store",
            "timeshift_charge","falling_die","titan_destroyed"])
}
fresh()
monitor([idle,function(){vars.tf2vr_grenade_ack<-1},function(){vars.tf2vr_projectile_ticket<-1},idle],
        ["grenade_take","grenade_throw"])
foreach (which in [0,1]) {
    hand=which
    local side=which==0?"_l":"_r"
    fresh()
    pilot.gun=Gun("mp_weapon_semipistol")
    monitor([idle,function(){vars.tf2vr_gun_ack<-1},
        function(){vars.tf2vr_gun_slot<-1;vars.tf2vr_gun_ack++},
        function(){vars.tf2vr_reload_magazine_out<-1;pilot.gun.ammo=0},
        function(){pilot.gun.ammo=14},function(){vars.tf2vr_reload_rounds<-1},idle],
        ["draw_primary"+side,"draw_secondary"+side,"reload_magazine_out"+side,
         "reload_magazine_in"+side,"reload_rack"+side])
    fresh()
    pilot.gun=Gun("mp_weapon_semipistol")
    pilot.gun.ammo=1
    monitor([idle,function(){vars.tf2vr_reload_magazine_out<-1;shoot();pilot.gun.gate=clock+0.3}],
            ["reload_magazine_out"+side,"recoil_pistol"+side])
    foreach(id,kind in {rspn101="automatic",semipistol="pistol",g2="rifle",smr="heavy",mastiff="shotgun",car="smg",lmg="lmg",dmr="sniper",mgl="antititan",epg="special"}) {
        fresh()
        pilot.gun=Gun("mp_weapon_"+id)
        monitor([idle,shoot,idle],["recoil_"+kind+side])
    }
    fresh()
    pilot.gun=Gun("mp_weapon_defender")
    monitor([idle,function(){pilot.attack=true;pilot.gun.charge=0.5},
             function(){pilot.attack=false},idle],["charge_rifle"+side])
}
fresh(true)
pilot.vel=Vec(250)
monitor([idle,function(){pilot.cycle=0.6},idle,function(){pilot.strike=true},idle,
         function(){pilot.power-=20}],
        multi?["titan_footstep","titan_melee"]:["titan_footstep","titan_melee","player_dodge"])
fresh(true)
monitor([idle,function(){pilot.core.charge=0.5},function(){pilot.core.charge=0;pilot.soul.ready=true},
         function(){pilot.soul.expires=clock+5},idle],["titan_core_charge","titan_core_ready","titan_core_active"])
fresh(true)
pilot.gun=Gun("mp_titanweapon_sniper")
monitor([idle,function(){pilot.gun.ads=true;pilot.gun.charge=0.5},function(){shoot();pilot.gun.charge=0},idle],
        ["charge_railgun","titan_rail_shot"])
foreach (id,kind in {mp_titanweapon_shoulder_rockets="recoil_titan_rockets",
                     mp_titanweapon_vortex_shield="shield_vortex",mp_titanweapon_heat_shield="shield_heat",mp_titanability_basic_block="shield_sword",mp_titanability_particle_wall="shield_wall",mp_titanability_gun_shield="shield_gun",mp_titanability_other_shield="titan_shield_start",phase_dash="titan_tactical"}) {
    fresh(true)
    pilot.gun=Gun(id)
    pilot.gear=[pilot.gun]
    monitor([idle,shoot,idle],[kind])
}
fresh(true)
pilot.gun=Gun("mp_titanweapon_flightcore_rockets")
monitor([idle,shoot,idle],["titan_flight"])
fresh(true)
pilot.gun=Gun("mp_titancore_laser_cannon")
monitor([idle,idle,idle],["titan_laser"])
fresh(true)
monitor([idle,dieNow,idle],["titan_destroyed"])

::enemy <- Pilot()
function nearby(actions,want,team=2,dist=100.0) {
    fresh()
    ::enemy=Pilot()
    enemy.team=team
    enemy.vel=Vec(240)
    rangeToPilot=dist
    steps=actions
    bound.npc_titan(enemy)
    expect(want)
}
function stepEdge(){enemy.cycle=0.65}
function dropTitan(){enemy.ground=false;enemy.vel=Vec(0,0,-800)}
function brake(){enemy.vel=Vec()}
function touch(){enemy.ground=true}
nearby([idle,stepEdge,idle],["enemy_footstep"])
nearby([idle,stepEdge,idle],[],1)
nearby([idle,stepEdge,idle],[],2,1800)
nearby([dropTitan,idle,brake,idle],[])
nearby([dropTitan,idle,brake,touch,idle],["titanfall"])
nearby([dropTitan,idle,function(){replay=true},function(){replay=false;brake();touch()}],[])
nearby([dropTitan,idle,brake,touch],[],2,3600)
nearby([dropTitan,idle,function(){clock+=1;brake();touch()}],[])
nearby([dropTitan,idle,function(){enemy.vel=Vec(0,0,100)},touch],[])
nearby([dropTitan,idle,function(){enemy.alive=false},touch],[])
class Projectile {
    gone=false
    name=""
    function ProjectileGetWeaponClassName(){return name}
    function GetOrigin(){return Vec()}
}
::grenade <- null
function detonate(id,dist,want) {
    fresh()
    rangeToPilot=dist
    grenade=Projectile()
    grenade.name=id
    steps=[idle,function(){::grenade.gone=true}]
    bound.grenade(grenade)
    expect(want)
}
detonate("frag",100,["explosion"])
detonate("satchel",900,[])
detonate("smoke",20,[])
fresh()
monitor([idle,thrust,descend,function(){thrust();pilot.doubleJump=true},idle,
         function(){pilot.doubleJump=false;descend()},land],["player_jump","player_double_jump","player_land"])
fresh()
monitor([idle,function(){pilot.phase=true},idle,function(){pilot.phase=false},function(){pilot.hanging=true},idle],
        ["player_phase_in","player_phase_out","player_wall_hang"])
fresh()
monitor([idle,function(){pilot.execution=true;pilot.strike=true},idle,function(){pilot.execution=false;pilot.strike=false},
         function(){pilot.strike=true},idle],["player_execution","player_melee"])
fresh(true)
monitor([idle,function(){pilot.dodging=true},idle,function(){pilot.dodging=false}],["player_dodge"])
fresh(true)
monitor([idle,function(){pilot.shield=0},idle,function(){pilot.shield=1},function(){pilot.shield=40},idle],
        ["shield_broken","shield_restored"])
fresh(true)
monitor([idle,function(){pilot.soul.expires=clock+0.15},idle,idle,function(){pilot.soul.doomed=true},idle],
        ["titan_core_active","titan_core_end","titan_doomed"])
fresh(true)
pilot.soul.doomed=true
pilot.shield=0
monitor([idle,idle,idle],[])
foreach(id,kind in {xo16="recoil_titan",predator_cannon="titan_predator",meteor="titan_thermite",leadwall="titan_leadwall",particle_accelerator="titan_splitter"}){
    fresh(true)
    pilot.gun=Gun("mp_titanweapon_"+id)
    monitor([idle,shoot,idle],[kind])
}
print("verified "+mode+"\n")
