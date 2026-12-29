"""Exercise the actual packaged Windows starter with a mock CircuitLord process."""
import hashlib, json, os, subprocess, tempfile, time, urllib.parse, zipfile
from pathlib import Path

if os.name != 'nt':
    raise SystemExit('Run this launcher test on Windows.')

with tempfile.TemporaryDirectory(prefix='TG & !case! %23 (#) ') as tmp:
    work = Path(tmp)
    kit = work/'TrueGear'
    with zipfile.ZipFile('build/TrueGear-Support.zip') as archive:
        archive.extractall(work)
    package = kit/'Titanfall2VR_truegear.zip'
    with zipfile.ZipFile(package) as z:
        version = json.loads(z.read('mods/Titanfall2VR_truegear/mod.json'))['Version']
    installer = work/'Programs/CircuitLordVRModInstaller/CircuitLordVRModInstaller.exe'
    installer.parent.mkdir(parents=True)
    output = installer.parent/'child.txt'
    mock = work/'mock.c'
    mock.write_text(r'''
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
int main(void) {
    const wchar_t *names[] = {L"XR_API_LAYER_PATH", L"XR_ENABLE_API_LAYERS",
                              L"TRUEGEAR_NO_CONTROLLER_HAPTICS", L"CIRCUITLORD_LOCAL_MANIFEST"};
    FILE *f = fopen("child.tmp", "wb");
    if (!f) return 1;
    for (int i = 0; i < 4; ++i) {
        const wchar_t *v = _wgetenv(names[i]);
        if (v) fwrite(v, sizeof(wchar_t), wcslen(v), f);
        fwrite(L"\n", sizeof(wchar_t), 1, f);
    }
    fclose(f);
    return rename("child.tmp", "child.txt");
}
''')
    subprocess.run([os.environ.get('CC','gcc'), mock.name, '-o', str(installer.relative_to(work))], cwd=work, check=True)
    folder = kit/'openxr'
    def run(*args, reject=False, custom=False):
        env = {k:v for k,v in os.environ.items() if not k.startswith(('XR_', 'TRUEGEAR_'))}
        env.update(APPDATA=tmp, LOCALAPPDATA=tmp)
        if custom:
            env.update(XR_API_LAYER_PATH='user', XR_ENABLE_API_LAYERS='existing')
        r = subprocess.run([os.environ['COMSPEC'], '/d', '/c', 'Start-TrueGear.cmd', *args],
                           env=env, cwd=work, capture_output=True, stdin=subprocess.DEVNULL, timeout=20)
        if reject:
            assert r.returncode and not output.exists(), (r.stdout,r.stderr)
            return
        assert r.returncode==0 and not r.stderr, (r.stdout,r.stderr)
        if '-Check' in args:
            assert b'XR_ENABLE_API_LAYERS=XR_APILAYER_TF2VR_truegear' in r.stdout
            assert not output.exists()
            return
        for _ in range(150):
            if output.exists(): break
            time.sleep(.02)
        path,layer,off,manifest = output.read_text(encoding='utf-16-le').splitlines()
        output.unlink()
        assert Path(manifest)==kit/'truegear-manifest-v4.json'
        obj=json.loads(Path(manifest).read_bytes())
        baseline=json.loads((kit/'catalog.in').read_bytes().replace(b'\r\n@\r\n',b'"local"'))
        entry,=[e for e in obj['titanfall2addons'] if e['id']=='Titanfall2VR_truegear']
        url = entry.pop('url')
        assert url.startswith('file:///') and Path(urllib.parse.unquote(url[8:]))==package
        entry['url']='local'
        assert obj==baseline
        assert entry['version']==version and entry['name']=='TrueGear Support'
        assert entry['sha256']==hashlib.sha256(package.read_bytes()).hexdigest()
        return path,layer,off

    enabled = (str(folder),'XR_APILAYER_TF2VR_truegear','')
    assert run()==enabled  # before the game path is known
    config=work/'BigWalkVRInstaller/settings.json'
    config.parent.mkdir()
    config.write_text(json.dumps({'Titanfall2Path': str(work/'game')}))
    old = work/'game/TF2VR/plugins/Titanfall2VR_truegear.dll'
    old.parent.mkdir(parents=True)
    old.write_bytes(b'old version')
    assert run()==enabled  # updating, same installer instance
    assert old.read_bytes()==b'old version'
    with zipfile.ZipFile(package) as z:
        z.extractall(work/'game/TF2VR')
    assert run()==enabled
    assert run('-NoControllerHaptics')==('','','1')
    assert run('-NoControllerHaptics',custom=True)==('user','existing','1')
    run('-Check')
    assert not (work/'Start-TrueGear.exe').exists()
    run('-unknown',reject=True)
    run(custom=True,reject=True)
    for file in (folder/'TF2VR_OpenXRVibrations.dll',folder/'truegear-openxr.json',package,kit/'catalog.in'):
        original=file.read_bytes()
        file.write_bytes(b'changed')
        run(reject=True)
        file.write_bytes(original)
    (folder/'unexpected.json').write_text('{}')
    run(reject=True)
print('Packaged CMD, first launch, update, play, opt-out, integrity and OpenXR checks OK')
