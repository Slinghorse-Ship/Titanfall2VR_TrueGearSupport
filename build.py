"""Offline-capable integration build. Runs only on the maintainer's machine."""
from pathlib import Path
import runpy, sys, subprocess, hashlib, zipfile
base=Path(__file__).resolve().parent
scripts=runpy.run_path(str(base/'integrate.py'))
src=base/'TrueGear.Native'
mod=scripts['MOD']
build=base/'build'
if len(sys.argv)!=3:raise SystemExit('build.py GAME_ROOT PATH_TO_TF2_VPK2TAR')
scripts['headers']()
proof=scripts['prepare'](Path(sys.argv[1]),Path(sys.argv[2]))
cc=['x86_64-w64-mingw32-g++','-std=c++17','-DNOMINMAX','-static','-O2','-I'+str(build/'include'),'-I'+str(src/'src')]
dll=build/'Titanfall2VR_TrueGear.dll'
subprocess.run([*cc,'-shared',*sorted((src/'src').glob('*.cpp')),'-lwinhttp','-o',dll],check=True)
test=build/'routes.exe'
subprocess.run([*cc,src/'tests/routes.cpp','-o',test],check=True)
cfg=src/'config/titanfall2-truegear.json'
subprocess.run([test,cfg,mod/'events.json'],check=True)
if any(token in dll.read_bytes().lower() for token in (b'openxr',b'xr_apilayer',b'tf2vr_bindhaptics',b'tg_setopenxr')):
    raise ValueError('Unexpected controller relay')
out=build/'Titanfall2VR_TrueGear.zip'
prefix='TF2VR/mods/TrueGear.Events/'
with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED) as z:
    z.write(dll,'TF2VR/plugins/'+dll.name)
    z.write(cfg,'TF2VR/plugins/TrueGear/'+cfg.name)
    for name in ['Northstar-LICENSE.txt','TrueGear-LICENSE.txt','JSON-LICENSE.txt']:
        z.write(base/name,prefix+name)
    z.write(mod/'mod.json',prefix+'mod.json')
    for f in sorted((mod/'mod/scripts/vscripts').glob('*.*nut')):
        z.write(f,prefix+f.relative_to(mod).as_posix())
    for item in proof['files'].values():
        path=item['output']
        data=(scripts['OUTPUT']/path).read_bytes()
        if hashlib.sha256(data).hexdigest()!=item['output_sha256']:raise ValueError(path)
        z.writestr(prefix+path,data)
with zipfile.ZipFile(out) as z:
    assert z.testzip() is None and len(z.namelist())==len(set(z.namelist()))==17
    assert not any('openxr' in p.lower() or 'starter' in p.lower() for p in z.namelist())
print(out,hashlib.sha256(out.read_bytes()).hexdigest())
