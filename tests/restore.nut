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
print("verified "+scenario+"\n")
