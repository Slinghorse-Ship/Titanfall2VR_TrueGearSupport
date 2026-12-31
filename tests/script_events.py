"""Run both addon scripts under stock Squirrel 3.2 with synthetic frames.
This exercises branches and state transitions, not Respawn's type checker."""
import pathlib, re, subprocess, sys, tempfile
root = pathlib.Path('mod/mod/scripts/vscripts')
# Stock Squirrel has no Respawn type checker. Check the original declarations
# before translating them, especially where a dynamic value reached TG_Kick.
client = (root/'tf2vr_signals.nut').read_text()
# GetDodgePower already returns float. Respawn rejects redundant casts at
# compile time. Exercise the exact getter expression in the simulator.
assert re.search(r'\bfloat\s+power\s*=\s*p\.GetDodgePower\(\s*\)\s*$', client, re.M), \
    'Read GetDodgePower directly without a redundant float cast'
for helper, args, declarations in [
    ('TG_Death', ('entity pilot', 'bool online', 'float now'), ('float age',)),
    ('TG_CampaignFrame', ('entity p',), ('entity pet', 'entity soul', 'float power', 'float fraction', 'int clip')),
    ('TG_Weapon', ('entity weapon', 'string side'), ('string id', 'float fraction')),
    ('TG_Inventory', ('string side',), ()),
    ('TG_Titan', ('entity p', 'entity active'), ('entity soul', 'string id', 'string cue', 'float charge')),
    ('TG_Monitor', (), ('entity pilot', 'entity weapon', 'string side')),
    ('TG_Nearby', ('entity npc',), ('entity p', 'vector origin', 'float distance')),
    ('TG_Blast', ('entity grenade',), ('entity p', 'vector end', 'float dist')),
]:
    block = client.split('function '+helper+'(', 1)[1].split('\n}', 1)[0]
    params = block.split(')', 1)[0]
    for arg in args:
        assert arg in params, f'{helper} needs a typed parameter: {arg}'
    for decl in declarations:
        assert re.search(r'^\s*'+decl+r'\s*=', block, re.M), f'{helper} needs {decl}'
assert re.search(r'string function TG_Ability\(\s*string id,\s*bool center\s*\)',client)
src = '\n'.join(p.read_text() for p in sorted(root.glob('tf2vr_*.nut')))
# Respawn's named file-local structs become separate tables in the simulator.
def state_table(m):
    fields = []
    for field in m[1].strip().splitlines():
        _, name, *value = field.split()
        fields.append(name+' = '+(value[-1] if value else 'null'))
    return '::'+m[2]+' <- {'+', '.join(fields)+'}'
src = re.sub(r'struct\s*\{([^{}]+)\}\s*(tgClient|tgServer|tgMenu)', state_table, src)
src = re.sub(r'#else.*?#endif', '', src, flags=re.S)
src = re.sub(r'^(?:untyped|global function .*|#.*)$','',src,flags=re.M)
src = re.sub(r'\b(?:void|string|float|entity|bool) function ', 'function ', src)
src = re.sub(r'\b(?:var|InputDef|array<string>|array<entity>|entity|int|bool|float|vector|string) (\w+)(?=\s*[,\)])',r'\1',src)
src = re.sub(r'\b(?:var|array<entity>|entity|int|bool|float|vector|string) (\w+) =', r'local \1 =', src)
src = src.replace('foreach ( entity ', 'foreach ( ').replace('thread TG_', 'TG_')
src = src.replace('WaitFrame()', 'if (!MockFrame()) return')
src = src.replace('int( Hud_GetScriptID( data.vguiElem ) )', 'Hud_GetScriptID( data.vguiElem )')
frames=pathlib.Path('tests/frames.nut').read_text()
setup=frames.split('\nTG_Observe()',1)[0]
with tempfile.TemporaryDirectory() as work:
    path=pathlib.Path(work)/'menu.nut'
    path.write_text(src+'\n'+setup+'\n'+pathlib.Path('tests/menu.nut').read_text())
    result=subprocess.run([sys.argv[1],str(path)],capture_output=True,text=True,timeout=10)
    if result.returncode or 'verified menu' not in result.stdout:
        print(result.stdout[-750:],result.stderr[-750:])
        raise SystemExit(1)
    print('OK menu')
restore=pathlib.Path('tests/restore.nut').read_text()
with tempfile.TemporaryDirectory() as work:
    path=pathlib.Path(work)/'session.nut'
    for scenario in ('map','checkpoint','missing','repeated','multiplayer'):
        path.write_text(src+'\n'+setup+f'\n::scenario <- "{scenario}"\n'+restore)
        result=subprocess.run([sys.argv[1],str(path)],capture_output=True,text=True,timeout=10)
        if result.returncode or 'verified '+scenario not in result.stdout:
            print(scenario,result.stdout[-750:],result.stderr[-750:])
            for line in re.findall(r'line\s*\[?(\d+)',result.stderr,re.I):
                print(line,path.read_text().splitlines()[int(line)-1])
            raise SystemExit(1)
        print('OK',scenario)
coverage = pathlib.Path('tests/coverage.nut').read_text()
rows = []
with tempfile.TemporaryDirectory() as work:
    path=pathlib.Path(work)/'coverage.nut'
    for mode in ('map','checkpoint','multiplayer'):
        path.write_text(src+'\n'+setup+f'\n::mode <- "{mode}"\n'+coverage)
        result=subprocess.run([sys.argv[1],str(path)],capture_output=True,text=True,timeout=10)
        if result.returncode or 'verified '+mode not in result.stdout:
            print(mode,result.stdout[-450:],result.stderr[-450:])
            for line in re.findall(r'line\s*\[?(\d+)',result.stderr,re.I):
                print(line,path.read_text().splitlines()[int(line)-1])
            raise SystemExit(1)
        hits = [line[4:] for line in result.stdout.splitlines() if line.startswith('cue ')]
        rows.extend(mode+' '+hit for hit in hits)
        print(mode, len(set(hit.split()[0] for hit in hits)), 'distinct game cues')
pathlib.Path('build/observations.txt').write_text('\n'.join(rows)+'\n')
src += '\n'+frames
with tempfile.TemporaryDirectory() as work:
    path=pathlib.Path(work)/'sim.nut'
    path.write_text(src)
    result=subprocess.run([sys.argv[1],str(path)],capture_output=True,text=True,timeout=10)
    if result.returncode or 'verified' not in result.stdout:
        print(result.stdout[-750:],result.stderr[-750:])
        for line in re.findall(r'line\s*\[?(\d+)',result.stderr+result.stdout,re.I):
            print(line,src.splitlines()[int(line)-1])
        raise SystemExit(1)
    actual=set(result.stdout.splitlines())-{'verified'}
    # The per-mode tests above verify the entire cue set with exact event order.
    actual.update(row.split()[1] for row in rows)
    wanted=set(re.findall(r"\| `([a-z_]+)` \|",pathlib.Path('PATTERNS.md').read_text()))
    assert len(wanted)==92 and actual==wanted,(wanted-actual,actual-wanted)
    print('All 92 cues reached from synthetic game signals, 512 damage cases, death/reset, slide, charge, reload and replay OK')
