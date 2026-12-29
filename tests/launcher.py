"""Test the packaged launcher with a simulated CircuitLord installation."""
import hashlib, json, os, subprocess, tempfile, time, zipfile
from pathlib import Path

with tempfile.TemporaryDirectory(prefix='Test VR ') as tmp:
    work = Path(tmp)
    kit = work/'TrueGear'
    with zipfile.ZipFile('build/TrueGear-Support.zip') as archive:
        archive.extractall(work)
    package = kit/'Titanfall2VR_truegear.zip'
    installer = work/'Programs/CircuitLordVRModInstaller/CircuitLordVRModInstaller.exe'
    installer.parent.mkdir(parents=True)
    output = installer.parent/'child.txt'
    mock = work/'mock.c'
    mock.write_text(r'''
#include <stdio.h>
#include <stdlib.h>
int main(void) {
    const char *names[] = {"XR_API_LAYER_PATH", "XR_ENABLE_API_LAYERS",
                           "TRUEGEAR_NO_CONTROLLER_HAPTICS", "CIRCUITLORD_LOCAL_MANIFEST"};
    FILE *f = fopen("child.tmp", "wb");
    if (!f) return 1;
    for (int i = 0; i < 4; ++i) {
        const char *v = getenv(names[i]);
        fprintf(f, "%s\n", v ? v : "");
    }
    fclose(f);
    return rename("child.tmp", "child.txt");
}
''')
    subprocess.run([os.environ.get('CC','gcc'), str(mock), '-o', str(installer)], check=True)
    base = work/'base.json'
    existing = {'id':'Titanfall2VR_bhaptics'}
    base.write_text(json.dumps({'schemaVersion':4, 'titanfall2addons':[existing]}))
    profile = work/'game/TF2VR'
    folder = profile/'mods/Titanfall2VR_truegear/openxr'
    config = work/'BigWalkVRInstaller/settings.json'
    config.parent.mkdir()

    def run(custom=False, reject=False):
        env = {k:v for k,v in os.environ.items() if not k.startswith(('XR_', 'TRUEGEAR_'))}
        env.update(APPDATA=tmp, LOCALAPPDATA=tmp)
        if custom:
            env.update(XR_API_LAYER_PATH='user', XR_ENABLE_API_LAYERS='existing')
        command = ['pwsh','-NoProfile','-NonInteractive','-File',str(kit/'Start-TrueGear.ps1'),
                   '-BaseManifest',str(base)]
        r = subprocess.run(command, env=env, capture_output=True, timeout=30)
        if reject:
            assert r.returncode and not output.exists(), (r.stdout,r.stderr)
            return
        assert r.returncode==0, (r.stdout,r.stderr)
        for _ in range(150):
            if output.exists(): break
            time.sleep(.02)
        path, layer, off, manifest = output.read_text().splitlines()
        output.unlink()
        assert Path(manifest)==kit/'truegear-manifest-v4.json'
        entries=json.loads(Path(manifest).read_bytes())['titanfall2addons']
        assert len(entries)==2 and entries[0]==existing
        assert entries[1]['name']=='TrueGear Support'
        assert entries[1]['repository']=='https://github.com/Slinghorse-Ship/Titanfall2VR_TrueGearSupport'
        assert entries[1]['version']=='0.2.4' and entries[1]['url']==package.as_uri()
        assert entries[1]['sha256']==hashlib.sha256(package.read_bytes()).hexdigest()
        return path,layer,off

    setup = ('','','1')
    assert run()==setup
    config.write_text(json.dumps({'Titanfall2Path': str(profile.parent)}))
    assert run()==setup
    with zipfile.ZipFile(package) as z:
        z.extractall(profile)
    assert run()==(str(folder),'XR_APILAYER_TF2VR_truegear','')
    run(custom=True,reject=True)
    for file in (folder/'TF2VR_QuestHaptics.dll', profile/'plugins/Titanfall2VR_truegear.dll',
                 folder/'truegear-openxr.json'):
        original=file.read_bytes()
        file.write_bytes(b'old version')
        assert run()==setup
        file.write_bytes(original)
    (folder/'unexpected.json').write_text('{}')
    run(reject=True)
    (folder/'unexpected.json').unlink()
    base.write_bytes((kit/'truegear-manifest-v4.json').read_bytes())
    run(reject=True)
print('Launcher setup, Quest forwarding, updates, integrity and catalog checks OK')
