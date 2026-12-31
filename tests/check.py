"""Inspect actual Player payloads from the mock worker, without a headset or vest."""
import base64, json, pathlib, re, subprocess, sys
from collections import defaultdict

source = '\n'.join(p.read_text(encoding="utf-8") for p in pathlib.Path('mod').rglob('*.nut'))
events = sorted(set(re.findall(r"\| `([a-z_]+)` \|", pathlib.Path("PATTERNS.md").read_text(encoding="utf-8"))))
for key in events:
    literal = key[:-1] if key.endswith(('_l','_r')) else key
    assert '"'+literal+'"' in source, key
assert 'BH_' not in source and 'PT_' not in source
assert len(events)==92, events


def decode(raw):
    envelope = json.loads(raw)
    assert envelope['Method']=='play_no_registered'
    body = json.loads(base64.b64decode(envelope['Body'],validate=True))
    assert body['keep']=='False' and body['name']==body['uuid']
    death = body['name'].startswith(('TF2VR_player_killed_', 'TF2VR_falling_die_'))
    assert 1 <= len(body['tracks']) <= (5 if death else 3)
    previous = 0
    for track in body['tracks']:
        assert track['action_type']=='Shake' and track['intensity_mode']=='Const'
        assert 14 <= track['start_intensity']==track['end_intensity'] <=100
        assert previous <= track['start_time'] < track['end_time'] <=200
        previous = track['end_time']
        motors = track['index']
        assert 1<=len(motors)==len(set(motors))<=8
        assert all(0<=i<=19 or 100<=i<=119 for i in motors)
    assert body['tracks'][0]['start_time']==0
    return body['uuid'],body['tracks']


def signature(tracks, include_level=True):
    # Compare motor sets for every ms, irrespective of IDs, array order,
    # and equivalent splits into adjacent tracks. Preserve silent gaps.
    frames = [None] * 200
    for t in tracks:
        signal = (frozenset(t['index']), t['start_intensity'] if include_level else None)
        for ms in range(t['start_time'], t['end_time']):
            frames[ms] = signal
    return tuple(frames)


def collisions(all_events, include_level):
    groups = defaultdict(list)
    for name,tracks in all_events.items():
        groups[signature(tracks,include_level)].append(name)
    return [names for names in groups.values() if len(names)>1]


lines = subprocess.check_output([str(pathlib.Path('build')/'test'), *events]).splitlines()
assert len(lines) == len(events)+5
by_event = {}
ids = set()
for key,raw in zip(events,lines):
    uid,tracks = decode(raw)
    assert uid.startswith('TF2VR_'+key+'_') and uid not in ids
    ids.add(uid)
    by_event[key] = tracks
    if key not in {'body_hit','player_killed','falling_die'}:
        assert max(t['start_intensity'] for t in tracks) <= 90
assert decode(lines[-5])[1][-1]['end_time']==110
assert decode(lines[-5])[1][0]['index']==[101,102]
for raw,key in zip(lines[-4:],('player_killed','falling_die','zipline','reload_magazine_in_l')):
    uid,tracks = decode(raw)
    assert uid.startswith('TF2VR_'+key+'_') and tracks==by_event[key], key
# Every pair of server/client submissions must yield a single decoded message.
paired = ['player_killed','falling_die','titan_destroyed','player_dodge',
          'timeshift_charge','grenade_store','player_jump','player_double_jump','player_land']
expected = paired*2 + ['explosion','player_killed']
delivered = subprocess.check_output([str(pathlib.Path('build')/'test'),'--campaign']).splitlines()
assert len(delivered)==len(expected)
for raw,key in zip(delivered,expected):
    uid,tracks = decode(raw)
    assert uid.startswith('TF2VR_'+key+'_') and tracks==by_event[key], key
print('Campaign duplicates merged in both orders, grenade hit and death both delivered')
burst = subprocess.check_output([str(pathlib.Path('build')/'test'),'--burst']).splitlines()
assert len(burst)==19
for raw,key in zip(burst,['player_slide'] + ['recoil_automatic_r']*18):
    uid,tracks = decode(raw)
    assert uid.startswith('TF2VR_'+key+'_') and tracks==by_event[key]
print('Slide and all 18 automatic shots delivered with overlapping controller input')

short = subprocess.check_output([str(pathlib.Path('build')/'test'),'--short-xr'],timeout=10).splitlines()
# Allow occasional late wake-ups under heavy CI load. A stop still cancels
# pending work even when the worker misses a frame.
assert 7 <= len(short) <= 10, len(short)
for raw in short:
    uid,tracks = decode(raw)
    assert uid.startswith('TF2VR_controller_both_') and len(tracks)==1
    assert tracks[0]['start_intensity']==30 and tracks[0]['end_time']==75
print('Short OpenXR signals forwarded before release:',len(short),'of 10')

recovered = subprocess.check_output([str(pathlib.Path('build')/'test'),'--overload'],timeout=15).splitlines()
assert [decode(raw)[1] for raw in recovered]==[by_event['player_land'],by_event['player_slide']]
print('Blocked transport dropped 18 overflow and 32 stale events, then recovered')

exact = collisions(by_event,True)
shape = collisions(by_event,False)
assert not exact and not shape, f'Collisions: exact={exact}, ignoring intensity={shape}'
# Prove the check sees through a reversed motor list and a strength change.
sample = by_event['player_jump'][0]
other = dict(sample,index=sample['index'][::-1])
assert signature([sample])==signature([other])
other.update(start_intensity=19,end_intensity=19)
assert signature([sample],False)==signature([other],False)
assert signature([sample])!=signature([other])
split = [dict(sample,end_time=55),dict(sample,start_time=55)]
assert signature([sample])==signature(split)

takeoff,lift = by_event['player_jump']
assert set(takeoff['index']) == {104,107,109,110,113,114,13,14}
assert set(lift['index']) == {104,105,106,107,5,6,9,10} and lift['end_time']==135
# Check the path over both panels, including left/right symmetry at each step.
for key in ('player_jump','player_land','player_slide','player_mantle','player_dodge',
            'begin_wallrun','end_wallrun','zipline','titan_core_charge','titan_melee',
            'titan_flight','recoil_titan','recoil_titan_rockets'):
    indices = set()
    for part in by_event[key]:
        assert set(part['index'])=={m^3 for m in part['index']}, key
        indices.update(part['index'])
    assert min(indices)<20 and max(indices)>=100, key
slide = by_event['player_slide']
assert [(t['start_time'], t['end_time'], t['start_intensity']) for t in slide] == [
    (0,60,53), (60,120,70), (120,200,53)]
assert [set(t['index']) for t in slide] == [
    {13,14,17,18}, {12,15,112,115}, {113,114,116,117,118,119}]
for t in slide:
    for landing in by_event['player_land']:
        if t['start_time'] < landing['end_time'] and landing['start_time'] < t['end_time']:
            assert set(t['index']).isdisjoint(landing['index'])
assert by_event['recoil_titan'][-1]['end_time']==100
assert by_event['recoil_titan_rockets'][-1]['end_time']==140
for side in 'lr':
    previous = 0
    for weapon,power,duration,onset in [('automatic',72,55,55),('pistol',78,105,70),
                                        ('rifle',82,115,75),('heavy',86,155,80),('shotgun',90,180,90)]:
        kick = by_event['recoil_'+weapon+'_'+side]
        first = kick[0]
        assert first['end_time']==onset and first['start_intensity']==power
        assert sum(m<8 for m in first['index'])>=2 and sum(100<=m<108 for m in first['index'])>=2
        assert kick[-1]['end_time']==duration
        # Compare the programmed envelopes, not a prediction of felt strength.
        weight = sum((t['end_time']-t['start_time'])*len(t['index'])*t['start_intensity'] for t in kick)
        assert weight>previous, weapon
        previous = weight
        for a,b in zip(kick,kick[1:]):
            assert a['end_time']==b['start_time'] and a['start_intensity']>b['start_intensity']
    charge = by_event['charge_rifle_'+side]
    assert min(charge[0]['index'])>=100 and max(charge[1]['index'])<8
    for rpm in (600,900,1080):
        assert by_event['recoil_automatic_'+side][-1]['end_time'] <= 60000/rpm
assert by_event['charge_railgun'][-1]['end_time']==80
assert by_event['heartbeat'][0]['index']==[5,9]
for name,rows,levels in [('player_killed',[4,3,2,1,0],[100,95,90,85,80]),
                         ('falling_die',[0,1,2,3,4],[60,70,80,90,100])]:
    wave = by_event[name]
    assert len(wave)==5 and [t['start_intensity'] for t in wave]==levels
    seen = set()
    for i,(track,row) in enumerate(zip(wave,rows)):
        assert (track['start_time'],track['end_time'])==(40*i,40*(i+1))
        front = set(range(row*4,row*4+4))
        motors = set(track['index'])
        assert motors == front | {100+m for m in front}
        assert not seen.intersection(motors)
        seen.update(motors)
    assert seen == set(range(20))|set(range(100,120))
assert len(by_event['body_hit'][0]['index'])==2
print('Death and fall: opposite 200 ms waves, each of 40 motors exactly once')
lower,upper,shoulders = by_event['zipline']
assert set(shoulders['index'])=={0,3,100,103,104,107}
assert lower['end_time'] < upper['start_time']
for track,row in ((lower,12),(upper,8)):
    front = set(range(row,row+4))
    assert set(track['index']) == front | {i+100 for i in front}
for side in 'lr':
    def steps(action):
        return by_event['reload_'+action+'_'+side]
    assert [t['index'][0]//4 for t in steps('magazine_out')]==[1,2,3]
    assert [t['index'][0]//4 for t in steps('magazine_in')]==[3,2,1]
    for action in ('magazine_in','magazine_out'):
        for t in steps(action):
            assert min(t['index'])<20 and max(t['index'])>=100
    first,second = steps('rack')
    assert second['start_time']-first['end_time'] >= 40
for key in ('titan_core_ready','titan_core_charge','titan_core_active','titan_tactical',
            'titan_laser','titan_melee','titan_shield_start','player_enter_titan','player_exit_titan'):
    assert len(by_event[key])>=2
levels = {
    28: {'draw_primary','draw_secondary','grenade_take','grenade_store'},
    32: {'heartbeat','healing','player_spawned'},
    38: {'reload_magazine_in','reload_magazine_out','reload_rack','timeshift_charge'},
    42: {'zipline','begin_wallrun','end_wallrun'},
    45: {'titan_footstep','player_mantle','grenade_throw'},
    72: {'recoil_automatic'},
    55: {'shield_damage','player_dodge','timeshift'},
    78: {'recoil_pistol'},
    82: {'recoil_rifle'},
    86: {'recoil_heavy'},
    65: {'impact','recoil_titan','titan_flight'},
    75: {'player_land','titanfall'},
    80: {'charge_rifle','charge_railgun','explosion','recoil_titan_rockets'},
    85: {'titan_hit','titan_destroyed'},
    90: {'recoil_shotgun'},
    100: {'body_hit','player_killed','falling_die'}
}
expected_level = {key:v for v,group in levels.items() for key in group}
expected_level.update({"recoil_smg":58,"recoil_lmg":77,"recoil_sniper":89,"recoil_antititan":88,"recoil_special":74,"player_double_jump":66,"player_phase_in":52,"player_phase_out":52,"player_execution":72,"player_melee":54,"player_wall_hang":39,"shield_broken":76,"shield_restored":42,"titan_core_end":50,"titan_doomed":82,"shield_vortex":60,"shield_heat":62,"shield_wall":59,"shield_sword":57,"shield_gun":60,"titan_rail_shot":87,"titan_predator":64,"titan_thermite":86,"titan_leadwall":84,"titan_splitter":63})
for key,tracks in by_event.items():
    event = key[:-2] if key.endswith(('_l','_r')) else key
    assert max(t['start_intensity'] for t in tracks)==expected_level.get(event,70), key
    if key.endswith('_l'):
        assert all(n%4<2 for t in tracks for n in t['index'])
        mirror = [dict(t,index=[n^3 for n in t['index']]) for t in tracks]
        assert signature(mirror)==signature(by_event[event+'_r']), key
reference = pathlib.Path('PATTERNS.md').read_text(encoding="utf-8")
for key,tracks in by_event.items():
    phases = ' → '.join(f"{t['start_time']}–{t['end_time']} ms · {t['start_intensity']} · "
                       + ' '.join(map(str,t['index'])) for t in tracks)
    assert f'| `{key}` | {phases} |' in reference, key
print(len(events), 'unique Shake timelines even without strength; mirrored hands, stop, disconnect and unload OK')

xr = subprocess.check_output([str(pathlib.Path("build")/"controller-test")]).splitlines()
assert len(xr)==8
for line,(event,indices,power,ms) in zip(xr[:3],[
    ("controller_l",[8,12,108,112],24,75),
    ("controller_r",[11,15,111,115],75,110),
    ("controller_both",[8,12,108,112,11,15,111,115],71,110)
]):
    envelope = json.loads(line)
    assert envelope["Method"]=="play_no_registered"
    body = json.loads(base64.b64decode(envelope["Body"],validate=True))
    assert body["uuid"].startswith("TF2VR_"+event+"_")
    t, = body["tracks"]
    assert t["action_type"]=="Shake" and t["index"]==indices
    assert t["start_intensity"]==t["end_intensity"]==power and t["end_time"]==ms
for line in xr[3:5]:
    uid,tracks = decode(line)
    assert uid.startswith('TF2VR_player_jump_') and tracks==by_event['player_jump']
uid,hit = decode(xr[5])
assert uid.startswith('TF2VR_body_hit_') and len(hit)==1
assert hit[0]['index']==[109,110] and hit[0]['start_intensity']==100 and hit[0]['end_time']==110
uid,tracks = decode(xr[6])
assert uid.startswith('TF2VR_player_slide_') and tracks==slide
assert decode(xr[7])[0].startswith('TF2VR_controller_both_')
print("OpenXR mock loader, opt-out, pass-through, hand merge, rate limit, jump/slide/hit overlap and stop OK")

# The default test enumerates events from the game. The optional isolated
# test passes only the resulting names into a minimal SDK-free build.
if '--isolated' in sys.argv:
    import shutil, tempfile
    with tempfile.TemporaryDirectory() as work:
        for path in ('src/effects.h','src/player.h','tests/mock/windows.h',
                     'tests/mock/winhttp.h','tests/core_only.cpp'):
            shutil.copyfile(path, pathlib.Path(work)/pathlib.Path(path).name)
        subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-pthread','-I.',
                        'core_only.cpp','-o','core'],cwd=work,check=True)
        core = pathlib.Path(work)/('core.exe' if sys.platform=='win32' else 'core')
        data = subprocess.check_output([str(core),*events],cwd=work).splitlines()
    assert len(data)==40*len(events)
    errors = []
    variant_ids = {}
    for case in range(40):
        sample = {}
        for j,key in enumerate(events):
            uid,tracks = decode(data[case*len(events)+j])
            assert uid.startswith('TF2VR_'+key+'_')
            assert variant_ids.setdefault(uid,tracks)==tracks, (uid, key, case)
            if case==16:
                assert tracks==by_event[key]
            sample[key] = tracks
        for names in collisions(sample,False):
            errors.append((case//8, case%8, names))
    assert not errors, f'Collisions by row and sector: {errors}'
    print('Isolated Player core: all 92 x 5 rows x 8 sectors OK with fake WinHTTP')
