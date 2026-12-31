"""Validate simulated game observations via the mock worker and render the QA matrix."""
import base64
from collections import defaultdict
import json
from pathlib import Path
import re
import subprocess
import sys

# Each description is a design intention. The play paths and signal columns
# below are measured separately from the script and wire-format fixtures.
intent = {
    'player_double_jump': 'Double jump. Two jets climb up either side of the back.',
    'player_phase_in': 'Phase shift starts. Front ribs close towards the spine.',
    'player_phase_out': 'Phase shift ends. Rebound from the back to the chest.',
    'player_execution': 'Execution sequence starts. Brace the back and strike the chest.',
    'player_melee': 'Pilot melee. A short forward push from the shoulders.',
    'player_wall_hang': 'Wall hang starts. A shoulder catch followed by a pull on both flanks.',
    'shield_broken': 'Shield reaches zero. The front splits towards both sides.',
    'shield_restored': 'First shield points return. Side panels close over the chest.',
    'titan_core_end': 'Core expires. Residual vibration sinks down the spine.',
    'titan_doomed': 'Titan enters doomed state. Two separated hull knocks.',
    'shield_vortex': 'Vortex Shield deploys. A short curl round the chest.',
    'shield_heat': 'Heat Shield deploys. Rising heat along the front.',
    'shield_wall': 'Particle Wall deploys. A broad panel opens horizontally.',
    'shield_sword': 'Sword block starts. Diagonal brace across the pilot.',
    'shield_gun': 'Gun Shield deploys. Upper front plate locks into place.',
    'titan_rail_shot': 'Plasma Railgun discharge. Hard bilateral kick down the back.',
    'titan_predator': 'Predator Cannon. Short paired rear pulses for sustained fire.',
    'titan_thermite': 'Thermite Launcher. A deep kick at the base of the cockpit.',
    'titan_leadwall': 'Leadwall. A wide blast across both shoulders and ribs.',
    'titan_splitter': 'Splitter Rifle. A central tap splits to the shoulders.',
    'begin_wallrun': 'Wallrun starts. Lift both flanks from waist to ribs.',
    'end_wallrun': 'Wallrun ends. Release the shoulders toward the belt.',
    'player_jump': 'Upward impulse or jump callback. Lift from the back into the chest.',
    'player_land': 'Touchdown after descent. Hit the hip corners and settle at the waist.',
    'player_slide': 'First grounded slide frame. Wrap around the hips once, with a 200 ms guard.',
    'player_mantle': 'Traversal starts. Pull from the shoulders into the abdomen.',
    'player_dodge': 'Dash callback or Titan power drop. Squeeze inward from both sides.',
    'zipline': 'Latch on. Raise two full bands into a shoulder tug.',
    'player_spawned': 'New live view. Mark readiness with one soft chest pulse.',
    'player_enter_titan': 'Pilot to Titan. Close the outer frame toward the chest.',
    'player_exit_titan': 'Titan to pilot. Open the frame away from the chest.',
    'player_killed': 'Local death. Sweep upward across the entire vest once.',
    'falling_die': 'Confirmed fatal fall or quick reset. Sweep downward to the waist.',
    'body_hit': 'Direct pilot damage. Keep full strength on the source pair.',
    'impact': 'Other damage. A weaker echo on the same pair distinguishes contact.',
    'explosion': 'Blast damage or nearby projectile expiry. Spread then fade at the edges.',
    'shield_damage': 'Shield loss. Collapse the front edges toward the chest.',
    'heartbeat': 'Low health. Two left chest taps every 820 ms while low.',
    'healing': 'Health rises. Soft central lift, at most once per 1.6 s.',
    'grenade_take': 'Pickup counter rises. Lift from belt to abdomen.',
    'grenade_store': 'Server confirms storage. Return from abdomen to belt.',
    'grenade_throw': 'Projectile counter rises. Roll over the shoulders to the front.',
    'timeshift_charge': 'Device charges or spends a charge. Draw inward across the back.',
    'timeshift': 'Large displacement on a time map. Alternate back, front and lower back.',
    'enemy_footstep': 'Nearby enemy stride. One low directional pulse, attenuated with distance.',
    'titanfall': 'Fast NPC descent and touchdown. Two low directional pulses.',
    'titan_footstep': 'Moving Titan crosses a half cycle. Low rear thud, then hip echo. 220 ms guard.',
    'titan_hit': 'Titan damage. Carry a broad hit from chest to back.',
    'titan_destroyed': 'Titan loss. Three descending bands, distinct from the full pilot wave.',
    'titan_core_ready': 'Core becomes available. Two separated upper back taps.',
    'titan_core_charge': 'Partial core charge. Lift through the center, scaled every 200 ms.',
    'titan_core_active': 'Core timer starts. Open from the center toward all four corners.',
    'titan_flight': 'Flight Core rockets active. Rising flank sweep every 300 ms.',
    'titan_laser': 'Laser Core active. Focus the upper back into the chest every 240 ms.',
    'titan_melee': 'Melee starts. Brace the sides, push forward, settle in the center.',
    'titan_shield_start': 'Shield activation. Expand upward on the front panel.',
    'titan_tactical': 'Center offhand activation. Alternate flanks, then join them.',
    'charge_railgun': 'Scoped railgun charge. Draw across both shoulders every 100 ms.',
    'recoil_titan': 'Titan shot. Broad front pulse rolls onto both shoulder blades.',
    'recoil_titan_rockets': 'Rocket offhand. Shoulder burst, pause, descending rear tail.',
}
handed = {
    'recoil_smg': 'SMG. A tight, short tap at the shoulder for high cyclic rates.',
    'recoil_lmg': 'LMG. Brace the shoulder blade, then transfer weight to the back.',
    'recoil_sniper': 'Sniper. A focused shoulder kick rolls down one side of the back.',
    'recoil_antititan': 'Anti-Titan weapon. Rear blast and a delayed side echo.',
    'recoil_special': 'Grenadier. A compact muzzle pulse followed by a low thud.',
    'draw_primary': 'Primary draw. Pull from rear flank to shoulder.',
    'draw_secondary': 'Secondary draw. Lift from hip to ribs.',
    'reload_magazine_out': 'Magazine released. Descend along the flank.',
    'reload_magazine_in': 'Clip count rises. Climb the flank with a final seating tap.',
    'reload_rack': 'Rack counter rises. Two separated shoulder taps.',
    'charge_rifle': 'Held charge. Pull forward every 100 ms while charging.',
    'recoil_automatic': 'Automatic shot. One short tap on both panels per shot.',
    'recoil_pistol': 'Pistol shot. Narrow two-panel tap and a high rear echo.',
    'recoil_rifle': 'Rifle shot. Wide chest and shoulder tap with a rear tail.',
    'recoil_heavy': 'Heavy shot. Broad two-panel pulse that fades down the back.',
    'recoil_shotgun': 'Shotgun shot. Strongest two-panel pulse, spreading to the flank.',
}
for action, purpose in handed.items():
    for side in ('l','r'):
        intent[action+'_'+side] = purpose

cases = {}
for line in Path('build/observations.txt').read_text().splitlines():
    mode,key,gain,yaw,row = line.split()
    cases.setdefault((mode,key), ' '.join((key,gain,yaw,row)))
expected = set(re.findall(r"\| `([a-z_]+)` \|",Path("PATTERNS.md").read_text(encoding="utf-8")))
assert expected==set(intent) and len(expected)==92
modes = ['map','checkpoint','multiplayer']
missing = [set(), {'grenade_store'},
           {'grenade_store','timeshift','timeshift_charge','falling_die'}]
for mode,skip in zip(modes,missing):
    got = {k for m,k in cases if m==mode}
    assert got == expected-skip, (mode,(expected-skip)^got)

data = '\n'.join(cases.values())+'\n'
received = subprocess.check_output([str(Path('build')/'test'),'--observations'],
                                   input=data.encode(),timeout=25).splitlines()
assert len(received)==len(cases)
samples = {}
for (mode,key),raw in zip(cases,received):
    envelope=json.loads(raw)
    assert envelope['Method']=='play_no_registered'
    body=json.loads(base64.b64decode(envelope['Body'],validate=True))
    assert body['name'].startswith('TF2VR_'+key+'_') and body['keep']=='False'
    tracks=body['tracks']
    assert samples.setdefault(key,tracks)==tracks, (mode,key)
    for t in tracks:
        assert t['action_type']=='Shake'
        assert 14<=t['start_intensity']==t['end_intensity']<=100
        assert 0<=t['start_time']<t['end_time']<=200
        assert 1<=len(t['index'])==len(set(t['index']))<=8

header = """# Vibration coverage

Each row starts with an observed simulated action. The test sends its first sampled gain, direction and height through the native worker to a mock Player. **M** is a fresh campaign map, **C** a checkpoint without the server callback and **P** multiplayer. A dash means that the fixture has no such trigger. The measured totals are 92, 91 and 88. Campaign fixtures include a time map.

**F/B** counts distinct front and back motors. Each phase shows milliseconds and Player strength. The fixtures sample half charge, a source ahead and nearby NPCs at 100 game units. See [all motor indices at nominal gain](../PATTERNS.md). Left and right refer to the wearer. The last column gives the intended sensation.

| Event | M C P | F/B | ms @ strength | Trigger and intended feel |
| --- | --- | --- | --- | --- |
"""
rows = []
seen=set()
paths=defaultdict(list)
for key, description in intent.items():
    tracks=samples[key]
    motors={n for t in tracks for n in t['index']}
    seen.update(motors)
    path=tuple(frozenset(t['index']) for t in tracks)
    paths[path].append(key)
    panels=f"{sum(n<20 for n in motors)}/{sum(n>=100 for n in motors)}"
    stages=' → '.join(f"{t['start_time']}–{t['end_time']} @ {t['start_intensity']}" for t in tracks)
    flags=' '.join(letter if (m,key) in cases else '–' for m,letter in zip(modes,'MCP'))
    rows.append(f"| `{key}` | {flags} | {panels} | {stages} | {description} |")
assert seen==set(range(20)) | set(range(100,120))
collisions=[keys for keys in paths.values() if len(keys)>1]
assert not collisions, collisions
footer = """
## Limits and evidence

- The simulator observes 92 distinct ordered motor paths with controller forwarding disabled in these examples even when intensity, timing, motor order within a stage and message IDs are ignored. This cannot predict how similar two effects will feel.
- A previous build received user confirmation of a working jump and correct left/right placement. The revised patterns, live multiplayer, the game-specific script compiler and physical playback remain unverified. A successful socket send only establishes transmission.
- Pilot walking has no dedicated step cue. Titan strides use animation, speed and ground contact. Blast proximity, reload detection and time shifts are estimates. Controller rumble is a separate fallback.
- A checkpoint lacks the grenade storage callback. Multiplayer uses ordinary pilot death for falls and has no campaign time device, dash callback or storage callback. A confirmed piloted Titan loss has a separate pattern.
- OpenXR Vibrations merges hands for 5 ms, or 30 ms within 500 ms of a game effect. A named cue clears pending rumble for at least 95 ms and through its nominal end. Independent named actions may overlap. The mock checks repeated callbacks, automatic fire during a slide, release, respawn, loss of view and VM shutdown.
- Each request ends within 200 ms. Reset or disconnect clears queued effects. An in-flight request can finish. With transport blocked, the test checks that the oldest 18 of 50 queued events are dropped, the remaining 32 expire and a new event is delivered after recovery.

Run [the software tests](../DEVELOPING.md#tests) to check this table. After reviewing any intentional changes, run `python3 tests/coverage.py --write` from the repository root.
"""
text=header+'\n'.join(rows)+'\n'+footer
path=Path('tests/COVERAGE.md')
if '--write' in sys.argv:
    path.write_text(text,encoding='utf-8')
assert path.read_text(encoding='utf-8')==text, 'Review the coverage matrix'
print(len(received),'mode/event pairs, 92 distinct motor paths, all 40 motors OK')
