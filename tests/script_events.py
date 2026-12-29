"""Run both addon scripts under stock Squirrel 3.2 with synthetic frames.
This exercises branches and state transitions, not Respawn's type checker."""
import pathlib, re, subprocess, sys, tempfile
root = pathlib.Path('mod/mod/scripts/vscripts')
src = '\n'.join(p.read_text() for p in sorted(root.glob('*.nut')))
src = re.sub(r'#else.*?#endif', '', src, flags=re.S)
src = re.sub(r'^(?:untyped|global function .*|#.*)$','',src,flags=re.M)
src = re.sub(r'\b(?:void|string|float|entity) function ', 'function ', src)
src = re.sub(r'\b(?:var|array<string>|array<entity>|entity|int|bool|float|vector|string) (\w+)(?=\s*[,\)])',r'\1',src)
src = re.sub(r'\b(?:array<entity>|entity|int|bool|float|vector|string) (\w+) =', r'local \1 =', src)
src = src.replace('foreach ( entity ', 'foreach ( ').replace('thread TG_', 'TG_')
src = src.replace('WaitFrame()', 'if (!MockFrame()) return')
src += '\n'+pathlib.Path('tests/frames.nut').read_text()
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
    wanted=set(re.findall(r"\| `([a-z_]+)` \|",pathlib.Path('PATTERNS.md').read_text()))
    assert len(wanted)==61 and actual==wanted,(wanted-actual,actual-wanted)
    print('All 61 cues reached from synthetic game signals, 512 damage cases, death/reset, charge, reload and replay OK')
