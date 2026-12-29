"""Build the profile ZIP and separate local CircuitLord launcher kit."""
import hashlib
import pathlib
import sys
import zipfile

root = pathlib.Path(__file__).resolve().parent
kit = root / 'build' / 'TrueGear'
kit.mkdir(parents=True, exist_ok=True)
addon = 'Titanfall2VR_truegear'
dll = pathlib.Path(sys.argv[1]) if len(sys.argv)>1 else root/'build'/(addon+'.dll')
layer = dll.with_name('TF2VR_QuestHaptics.dll')
if not layer.is_file():
    raise FileNotFoundError(f'Build {layer} alongside the Northstar plugin first')
mod = root/'mod'
package = kit/(addon+'.zip')
with zipfile.ZipFile(package,'w',zipfile.ZIP_DEFLATED) as z:
    z.write(root/'Northstar-LICENSE.txt', 'mods/'+addon+'/Northstar-LICENSE.txt')
    z.write(dll, 'plugins/'+addon+'.dll')
    z.write(layer, 'mods/'+addon+'/openxr/'+layer.name)
    z.write(root/'installer'/'truegear-openxr.json', 'mods/'+addon+'/openxr/truegear-openxr.json')
    for f in [mod/'mod.json', *sorted((mod/'mod/scripts/vscripts').glob('tf2vr_*.nut'))]:
        z.write(f, 'mods/'+addon+'/'+f.relative_to(mod).as_posix())
digest = kit/(package.name+'.sha256')
digest.write_text(hashlib.sha256(package.read_bytes()).hexdigest()+'\n')
launcher = root/'installer'
script = kit/'Start-TrueGear.ps1'
script.write_bytes((launcher/script.name).read_bytes())
cmd = (launcher/'Start-TrueGear.cmd').read_bytes().replace(b'\r\n', b'\n')
with zipfile.ZipFile(kit.parent/'TrueGear-Support.zip','w',zipfile.ZIP_DEFLATED) as z:
    z.writestr('Start-TrueGear.cmd', cmd.replace(b'\n', b'\r\n'))
    for f in [package, digest, script, root/'README.md', root/'CREDITS.md',
              root/'PATTERNS.md', root/'Northstar-LICENSE.txt']:
        z.write(f, 'TrueGear/'+f.name)
print(package, digest.read_text().strip())
