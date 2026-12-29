"""Portable launcher for an existing local ROG catalog and its Python runtime."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import zipfile


def digest(data):
    return hashlib.sha256(data).hexdigest()


def verified_layer(archive, game):
    if not game:
        return None
    profile = Path(game) / 'TF2VR'
    rel = 'mods/Titanfall2VR_truegear/openxr/'
    folder = profile / rel
    if not folder.is_dir():
        return None
    if ';' in str(folder) or [p.name for p in folder.iterdir() if p.suffix.lower() == '.json'] != ['truegear-openxr.json']:
        raise ValueError('Unexpected OpenXR path or manifest directory')
    for member in ('plugins/Titanfall2VR_truegear.dll', rel+'TF2VR_QuestHaptics.dll', rel+'truegear-openxr.json'):
        file = profile / member
        if not file.is_file() or digest(file.read_bytes()) != digest(archive.read(member)):
            return None
    return str(folder.absolute())


def main():
    parser = argparse.ArgumentParser()
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('-ControllerHaptics', action='store_true')
    mode.add_argument('-NoControllerHaptics', action='store_true')
    args = parser.parse_args()
    kit = Path(__file__).resolve().parent
    local = Path(os.environ['LOCALAPPDATA'])
    base = local / 'TF2VR-TrueGear' / 'truegear-manifest-v4.json'
    exe = local / 'Programs' / 'CircuitLordVRModInstaller' / 'CircuitLordVRModInstaller.exe'
    catalog = json.loads(base.read_text(encoding='utf-8-sig'))
    addon = 'Titanfall2VR_truegear'
    entries = [e for e in catalog['titanfall2addons'] if e['id'] == addon]
    if catalog['schemaVersion'] != 4 or len(entries) != 1:
        raise ValueError('Expected one TrueGear entry in the local CircuitLord v4 catalog')
    package = kit / (addon+'.zip')
    sha = digest(package.read_bytes())
    if sha != (kit / (addon+'.zip.sha256')).read_text().strip():
        raise ValueError('Unexpected TrueGear ZIP checksum')
    env = os.environ.copy()
    folder = None
    with zipfile.ZipFile(package) as archive:
        meta = json.loads(archive.read('mods/'+addon+'/mod.json'))
        if meta['Name'] != addon:
            raise ValueError('Unexpected mod name')
        entries[0].update(name='TrueGear Support', author='Slinghorse-Ship',
                          repository='https://github.com/Slinghorse-Ship/Titanfall2VR_TrueGearSupport',
                          version=meta['Version'], url=package.as_uri(),
                          sha256=sha, size=package.stat().st_size)
        if not args.NoControllerHaptics:
            if env.get('XR_API_LAYER_PATH') or env.get('XR_ENABLE_API_LAYERS'):
                raise ValueError('OpenXR settings already exist. Use Start-TrueGear.cmd -NoControllerHaptics.')
            config = Path(env['APPDATA']) / 'BigWalkVRInstaller' / 'settings.json'
            if config.is_file():
                game = json.loads(config.read_text(encoding='utf-8-sig')).get('Titanfall2Path')
                folder = verified_layer(archive, game)
    # Leave the installed catalog, desktop shortcuts and game untouched.
    output = kit / 'rog-catalog-v4.json'
    output.write_text(json.dumps(catalog, ensure_ascii=False), encoding='utf-8')
    env['CIRCUITLORD_LOCAL_MANIFEST'] = str(output)
    if folder:
        env.pop('TRUEGEAR_NO_CONTROLLER_HAPTICS', None)
        env.update(XR_API_LAYER_PATH=folder, XR_ENABLE_API_LAYERS='XR_APILAYER_TF2VR_truegear')
    else:
        env['TRUEGEAR_NO_CONTROLLER_HAPTICS'] = '1'
        if not args.NoControllerHaptics:
            print('After updating, close CircuitLord and reopen Start-TrueGear.cmd before playing.')
    subprocess.Popen([str(exe)], cwd=exe.parent, env=env)


if __name__ == '__main__':
    main()
