// New VM for each run. A checkpoint starts only the client, even though
// Northstar has created a server VM. Never call TG_Campaign in that case.
multi = scenario == "multiplayer"
local started = scenario == "map" || scenario == "missing" || scenario == "repeated"
local callbacks = scenario == "map" || scenario == "repeated"
if ( started )
    TG_Campaign()
if ( scenario == "repeated" )
    TG_Campaign()
TG_Observe()
TG_Observe()
assert(damageBindings == 513 && killBindings == (started ? 1 : 0))

function countCue(key) {
    local n = 0
    foreach (event in history)
        if (event == key)
            n++
    return n
}
function blank() {}
function die() { pilot.alive=false; pilot.hp=0 }
function respawn() { pilot.alive=true; pilot.hp=100 }

// Replay the local player's 117-point grenade hit and subsequent death.
// Leave the dead frame visible: the client must emit just one transition.
steps = [blank, function() {
    TG_Damage(117,Vec(),DF_EXPLOSION,107,null)
    clock += 0.013
    die()
}, blank, blank]
TG_Monitor()
assert(countCue("explosion")==1 && countCue("player_killed")==1)
if ( callbacks ) {
    bound.kill(pilot,null,107)
    if (scenario=="repeated") bound.kill(pilot,null,107)
}
assert(countCue("player_killed")==(scenario=="repeated"?3:(callbacks?2:1)))
// The native worker tests cover merging the two sources in both orders.
history.clear()
steps = [respawn,function() {
    TG_Damage(110,Vec(),DF_IMPACT,eDamageSourceId.fall,null)
    die()
},blank]
TG_Monitor()
assert(countCue("falling_die")== (multi?0:1))
assert(countCue("player_killed")== (multi?1:0))

// A stale fall, a different damage source or a new view cannot be attributed
// to the preceding fall. Starting dead, replay, and a lost view stay silent.
history.clear()
steps=[blank,respawn,function(){replay=true;die()},function(){replay=false},blank]
TG_Monitor()
assert(countCue("player_killed")==0 && countCue("falling_die")==0)
function fallHit() {TG_Damage(10,Vec(),DF_IMPACT,eDamageSourceId.fall,null)}
steps=[respawn,fallHit,blank,blank,die,respawn,fallHit,function() {
    TG_Damage(117,Vec(),DF_EXPLOSION,107,null)
    die()
}]
TG_Monitor()
assert(countCue("player_killed")==2 && countCue("falling_die")==0)
history.clear()
steps=[respawn,function(){::pilot=Pilot();die()},respawn,function(){clock-=1;die()}]
TG_Monitor()
assert(countCue("player_killed")== (multi?1:0))

// Ignore a load or large pause between the last living and first dead frame.
steps=[respawn,function(){clock+=1;die()}]
TG_Monitor()
assert(countCue("player_killed")== (multi?2:0))

// No destruction on loss of contact or disembark. A continuous, confirmed
// live-to-dead transition of the local Titan is required.
history.clear()
steps=[respawn,function(){pilot.pet=Pilot()},function(){pilot.pet=null},
       function(){pilot.titan=true},function(){pilot.titan=false}]
TG_Monitor()
assert(countCue("titan_destroyed")==0)
steps=[function(){pilot.pet=Pilot()},function(){pilot.pet.hp=0},
       function(){pilot.pet.alive=false},blank]
TG_Monitor()
assert(countCue("titan_destroyed")== (multi?0:1))
steps=[function(){pilot.titan=true;pilot.power=70.0},function(){pilot.power=85.0},
       function(){pilot.power=50.0},blank,function(){pilot.power=49.9},die,blank]
TG_Monitor()
assert(countCue("player_dodge")== (multi?0:1))
assert(countCue("titan_destroyed")== (multi?0:2))
assert(countCue("player_killed")== (multi?1:0))

history.clear()
steps=[function(){respawn();pilot.titan=false;pilot.gear=[Gun("other")]},
       function(){pilot.gear[0].charge=0.7},
       function(){pilot.gear=[Gun("mp_ability_timeshift")]},
       function(){pilot.gear[0].charge=0.1},function(){pilot.gear[0].charge=0.6},
       function(){pilot.gear[0].charge=0.0;pilot.gear[0].ammo--},blank]
TG_Monitor()
assert(countCue("timeshift_charge")== (multi?0:1))
steps=[blank,function(){pilot.gear[0].ammo--},blank]
TG_Monitor()
assert(countCue("timeshift_charge")== (multi?0:2))
assert(countCue("grenade_store")==0)
if (started) {
    bound.tf2vr_store_grenade(pilot,[])
    assert(countCue("grenade_store")==1)
}
// Every scenario uses the same local slide signal, independent of server callbacks.
history.clear()
notes.clear()
function beginSlide() { pilot.sliding=true }
function endSlide() { pilot.sliding=false }
function airborne() { pilot.ground=false }
function onGround() { pilot.ground=true }
steps=[function(){::pilot=Pilot();pilot.crouched=true;pilot.vel=Vec(360)},
       blank,blank,blank,beginSlide,blank,blank,airborne,onGround,blank,endSlide]
TG_Monitor()
assert(countCue("player_slide")==1)
assert(notes.find("slide start")!=null && notes.find("slide end")!=null)

// A landing can start a slide. A jump immediately afterwards must still fire.
history.clear()
steps=[function(){airborne();pilot.vel=Vec(230,0,-200)},beginSlide,
       function(){onGround();pilot.vel=Vec(310)},blank,
       function(){endSlide();airborne();pilot.vel=Vec(260,0,290)}]
TG_Monitor()
assert(countCue("player_slide")==1 && countCue("player_land")==1 && countCue("player_jump")==1)

// Ignore a slide while loading, watching a replay or returning to a held
// state after a reset. A new slide after a real release must still work.
history.clear()
steps=[function(){onGround();beginSlide()},blank,endSlide,
       function(){replay=true;beginSlide()},function(){replay=false},blank,endSlide,
       function(){clock+=1;beginSlide()},endSlide,function(){clock-=1;beginSlide()},
       blank,endSlide,function(){::pilot=Pilot();beginSlide()},blank]
TG_Monitor()
assert(countCue("player_slide")==0)
steps=[endSlide,beginSlide,blank,endSlide,beginSlide,blank,endSlide]
TG_Monitor()
assert(countCue("player_slide")==2)

// No cue from crouching, short airborne taps, wallruns, ropes, ledges or Titans.
history.clear()
steps=[blank,function(){pilot.crouched=true},blank,function(){airborne();beginSlide()},
       endSlide,onGround,function(){pilot.wall=true;beginSlide()},endSlide,
       function(){pilot.wall=false;pilot.line=true;beginSlide()},endSlide,
       function(){pilot.line=false;pilot.ledge=true;beginSlide()},endSlide,
       function(){pilot.ledge=false;pilot.titan=true},beginSlide,blank,endSlide]
TG_Monitor()
assert(countCue("player_slide")==0)
// Run the entire client monitor with either hand, including multiplayer
// without any campaign callbacks. A view of another player must stay quiet.
function startBurst() {
    ::pilot=Pilot()
    pilot.gun=Gun("mp_weapon_r97")
    pilot.gun.ammo=18
}
function fireRound() { pilot.sliding=true; pilot.gun.ammo-- }
frameInterval=1.0/18.0
foreach (weaponHand in [0,1]) {
    hand=weaponHand
    history.clear()
    steps=[startBurst]
    for(local i=0;i<18;i++) steps.append(fireRound)
    steps.append(blank)
    TG_Monitor()
    assert(countCue("player_slide")==1)
    assert(countCue("recoil_automatic_l")== (hand==0?18:0))
    assert(countCue("recoil_automatic_r")== (hand==1?18:0))
}
if (multi) {
    assert(killBindings==0)
    history.clear()
    steps=[startBurst,function(){viewTarget=Pilot()},fireRound,fireRound,
           function(){viewTarget=null},blank,function(){replay=true},endSlide,fireRound,
           function(){replay=false},blank]
    TG_Monitor()
    assert(countCue("player_slide")==0 && countCue("recoil_automatic_r")==0)
    steps=[startBurst,die,blank,respawn,fireRound,blank]
    TG_Monitor()
    assert(countCue("player_killed")==1 && countCue("player_slide")==1)
    assert(countCue("recoil_automatic_r")==1)
}
print("verified "+scenario+"\n")
