"""Build the seven campaign overlays from the user's own unmodified install."""
from pathlib import Path
import hashlib, shutil, sys, urllib.request, json
ROOT=Path(__file__).resolve().parent
MOD=ROOT/'TF2VR'/'mods'/'TrueGear.Events'
OUTPUT=ROOT/'build'/'generated'
sys.path.insert(0,str(MOD/'tools'))
import build_vr_overrides as overlays

def prepare(game,extractor):
    source=game.resolve()/'TF2VR'/'mods'/'TrueGear.Events'
    if not (source.parent/'Titanfall2VR.Cockpit').is_dir():
        raise ValueError('Provide the Titanfall2 directory containing TF2VR')
    tool=OUTPUT/overlays.VPK_EXTRACTOR
    tool.parent.mkdir(parents=True,exist_ok=True)
    if extractor.resolve()!=tool.resolve():
        shutil.copyfile(extractor,tool)
    overlays.build(OUTPUT,source_mod_root=source)
    records=overlays.check(OUTPUT,source_mod_root=source)
    if set(records['files'])!=set(overlays.FILES):raise RuntimeError('Incomplete overlay set')
    expected=json.loads((ROOT/'sources.json').read_text())['inputs']
    actual={f:item['source_sha256'] for f,item in records['files'].items()}
    if expected!=actual:raise ValueError('Different game sources. Review changes before packaging.')
    print('Verified',len(records['files']),'overlays')
    return records

def headers():
    dest=ROOT/'build'/'include'/'json.hpp'
    dest.parent.mkdir(parents=True,exist_ok=True)
    if not dest.exists():
        url='https://raw.githubusercontent.com/vr-commiter/Titanfall2/50e61401bc894578235d93dda4ddd88fff01392e/TrueGear.Native/vendor/nlohmann/json.hpp'
        with urllib.request.urlopen(url,timeout=45) as response:
            data=response.read(1100000)
    else:
        data=dest.read_bytes()
    data=data.replace(b'\r\n',b'\n')
    if hashlib.sha256(data).hexdigest()!='9bea4c8066ef4a1c206b2be5a36302f8926f7fdc6087af5d20b417d0cf103ea6':
        raise ValueError('Unexpected json.hpp')
    dest.write_bytes(data)

if __name__=='__main__':
    if len(sys.argv)!=3:raise SystemExit('integrate.py GAME_ROOT PATH_TO_TF2_VPK2TAR')
    headers()
    prepare(Path(sys.argv[1]),Path(sys.argv[2]))
