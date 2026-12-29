"""Exercise the packaged PowerShell and ROG entry points with a dummy installer on Linux."""
import hashlib, json, os, shutil, subprocess, sys, tempfile, time, zipfile
from pathlib import Path

kit = Path('build/TrueGear').resolve()
ps = kit/'Start-TrueGear.ps1'
for suffix, switch in [('', ''), ('-Quest', '-ControllerHaptics'), ('-GameOnly', '-NoControllerHaptics')]:
    cmd = (kit/f'Start-TrueGear{suffix}.cmd').read_text()
    for script in ('Start-TrueGear.ps1', 'Start-TrueGear-ROG.py'):
        assert cmd.split(script+'"')[1].splitlines()[0].strip() == switch

with tempfile.TemporaryDirectory(prefix='Test VR ') as tmp:
    work = Path(tmp)
    installer = work/'fake installer'
    output = work/'child.json'
    installer.write_text("""#!/usr/bin/env python3
import os, json, pathlib
keys = ('XR_API_LAYER_PATH', 'XR_ENABLE_API_LAYERS', 'TRUEGEAR_NO_CONTROLLER_HAPTICS',
        'CIRCUITLORD_LOCAL_MANIFEST')
pathlib.Path("child.tmp").write_text(json.dumps([os.environ.get(k) for k in keys]))
pathlib.Path("child.tmp").rename("child.json")
""")
    installer.chmod(0o755)
    base = work/'base.json'
    base.write_text('{"schemaVersion":4,"titanfall2addons":[{"id":"Titanfall2VR_bhaptics"}]}')
    profile = work/'game/TF2VR'
    folder = profile/'mods/Titanfall2VR_truegear/openxr'
    config = work/'BigWalkVRInstaller/settings.json'
    config.parent.mkdir()
    local = work/'TF2VR-TrueGear'
    local.mkdir()
    original_catalog = local/'truegear-manifest-v4.json'
    older = json.loads(base.read_text())
    older['titanfall2addons'].append({'id':'Titanfall2VR_truegear','version':'0.1.4'})
    original_catalog.write_text(json.dumps(older))
    rog_exe = work/'Programs/CircuitLordVRModInstaller/CircuitLordVRModInstaller.exe'
    rog_exe.parent.mkdir(parents=True)
    rog_exe.symlink_to(installer)

    def run(*args, custom=False, reject=False):
        env = {k:v for k,v in os.environ.items() if not k.startswith(('XR_', 'TRUEGEAR_'))}
        env['APPDATA']=tmp
        if custom:
            env.update(XR_API_LAYER_PATH='user', XR_ENABLE_API_LAYERS='existing')
        env['LOCALAPPDATA']=tmp
        command = ([sys.executable,'-I','-B',str(kit/'Start-TrueGear-ROG.py')] if rog else
                   ['pwsh','-NoProfile','-File',str(ps),'-BaseManifest',str(base),'-Installer',str(installer)])
        r = subprocess.run([*command,*args], env=env, capture_output=True, text=True)
        if reject:
            assert r.returncode and not output.exists(), (r.stdout,r.stderr)
            return
        assert r.returncode==0, (r.stdout,r.stderr)
        for _ in range(150):
            if output.exists(): break
            time.sleep(.02)
        path, layer, off, manifest = json.loads(output.read_text())
        output.unlink()
        assert Path(manifest)==kit/('rog-catalog-v4.json' if rog else 'truegear-manifest-v4.json')
        assert json.loads(original_catalog.read_text()) == older
        entries=json.loads(Path(manifest).read_text())['titanfall2addons']
        assert len(entries)==2 and entries[0]==older['titanfall2addons'][0]
        package=kit/'Titanfall2VR_truegear.zip'
        assert entries[1]['name']=='TrueGear Support'
        assert entries[1]["repository"]=="https://github.com/Slinghorse-Ship/Titanfall2VR_TrueGearSupport"
        assert entries[1]['version']=='0.2.0' and entries[1]['url']==package.as_uri()
        assert entries[1]['sha256']==hashlib.sha256(package.read_bytes()).hexdigest()
        return path,layer,off

    disabled = (None,None,'1')
    enabled = (str(folder),'XR_APILAYER_TF2VR_truegear',None)
    for rog in (False,True):
        output=(rog_exe if rog else installer).parent/'child.json'
        if config.exists(): config.unlink()
        assert run()==disabled
        config.write_text(json.dumps({'Titanfall2Path': str(profile.parent)}))
        assert run()==disabled
        with zipfile.ZipFile(kit/'Titanfall2VR_truegear.zip') as z:
            z.extractall(profile)
        assert run()==enabled
        assert run('-ControllerHaptics')==enabled
        assert run('-NoControllerHaptics')==disabled
        assert run('-NoControllerHaptics', custom=True)==('user','existing','1')
        run('-ControllerHaptics','-NoControllerHaptics',reject=True)
        run(custom=True,reject=True)
        bridge=folder/'TF2VR_QuestHaptics.dll'
        original=bridge.read_bytes()
        bridge.write_bytes(b'wrong layer')
        assert run()==disabled
        bridge.write_bytes(original)
        (profile/'plugins/Titanfall2VR_truegear.dll').write_bytes(b'old version')
        assert run()==disabled
        (folder/'unexpected.json').write_text('{}')
        run(reject=True)
        (folder/'unexpected.json').unlink()
        shutil.rmtree(profile)
print('PowerShell and ROG launchers with fake installer: setup, default, opt-out, update and guards OK')
