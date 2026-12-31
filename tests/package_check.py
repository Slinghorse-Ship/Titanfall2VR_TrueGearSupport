import hashlib, json, pathlib, zipfile

kit = pathlib.Path('build/TrueGear').resolve()
with zipfile.ZipFile(kit.parent/'TrueGear-Support.zip') as archive:
    template = archive.read('TrueGear/catalog.in')
    assert template.count(b'\r\n@\r\n') == 1
    manifest = json.loads(template.replace(b'\r\n@\r\n', b'"local"'))
assert manifest['schemaVersion']==4
addons = {a['id']: a for a in manifest['titanfall2addons']}
assert 'Titanfall2VR_bhaptics' in addons
name = 'Titanfall2VR_truegear'
entry = addons[name]
assert entry['name']=='TrueGear Support'
assert entry['url']=='local'
package = kit/(name+'.zip')
assert entry['size']==package.stat().st_size
assert entry['sha256']==hashlib.sha256(package.read_bytes()).hexdigest()
with zipfile.ZipFile(package) as z:
    assert z.testzip() is None
    mod = 'mods/'+name+'/'
    meta = json.loads(z.read(mod+'mod.json'))
    assert meta['Name']==name and meta['Version']==entry['version']
    assert meta['PluginDependencies']==['TF2VR_TRUEGEAR']
    dll = 'plugins/'+name+'.dll'
    assert z.read(dll).startswith(b'MZ')
    xr = mod+'openxr/truegear-openxr.json'
    layer = json.loads(z.read(xr))['api_layer']
    assert layer['name']=='XR_APILAYER_TF2VR_truegear'
    import posixpath
    relay = posixpath.normpath(posixpath.join(posixpath.dirname(xr),layer['library_path']))
    assert relay==mod+'openxr/TF2VR_OpenXRVibrations.dll'
    plugin, bridge = z.read(dll), z.read(relay)
    assert b'TrueGear Support\0' in plugin and b'TrueGear Player Standalone' not in plugin
    assert bridge.startswith(b'MZ') and bridge!=plugin
    assert b'bhaptics_library.dll' not in plugin.lower()
    assert b'bhaptics_library.dll'.decode().encode('utf-16le') not in plugin.lower()
    assert b'TG_Play' in plugin and b'TG_Log' in plugin and b'TG_SetOpenXR' in plugin
    for old in [b'BH_Play',b'PT_Kick',b'ProTube',b'bhaptics']:
        assert old.lower() not in plugin.lower()
    assert b'_v22_' in plugin and entry['version'].encode('ascii') in plugin and b'register_app' in plugin
    assert b'CreateInterface' in plugin and b'xrNegotiateLoaderApiLayerInterface' not in plugin
    assert b'xrNegotiateLoaderApiLayerInterface' in bridge and b'TF2VR_BindHapticsV1' in bridge
    for forbidden in (b'CreateInterface', b'winhttp.dll', b'play_no_registered', b'Northstar.dll'):
        assert forbidden.lower() not in bridge.lower()
    assert z.read(mod+'Northstar-LICENSE.txt')==pathlib.Path('Northstar-LICENSE.txt').read_bytes()
    assert len(z.namelist())==len(set(z.namelist()))
    manifest=json.loads(pathlib.Path("build/generated/vr_overrides.manifest.json").read_text())
    assert len(manifest['files'])==7
    extra={mod+'titanfall2-truegear.json',mod+'TrueGear-LICENSE.txt',mod+'JSON-LICENSE.txt'}
    for record in manifest['files'].values():
        path=mod+record['output']
        assert hashlib.sha256(z.read(path)).hexdigest()==record['output_sha256']
        extra.add(path)
    assert set(z.namelist())==extra | {dll,mod+'mod.json',mod+'Northstar-LICENSE.txt',xr,relay} | {
        mod+'mod/scripts/vscripts/'+s['Path'] for s in meta['Scripts']}
with zipfile.ZipFile(kit.parent/'TrueGear-Support.zip') as outer:
    docs = {'CREDITS.md','PATTERNS.md','Northstar-LICENSE.txt','README.md'}
    checksum = package.name+'.sha256'
    files = docs | {'catalog.in', 'openxr/TF2VR_OpenXRVibrations.dll',
                    'openxr/truegear-openxr.json', package.name, checksum}
    assert outer.testzip() is None
    assert sorted(outer.namelist()) == ['Start-TrueGear.cmd'] + sorted('TrueGear/'+f for f in files)
    for file in docs:
        assert outer.read('TrueGear/'+file)==pathlib.Path(file).read_bytes()
    assert outer.read('TrueGear/'+package.name)==package.read_bytes()
    assert outer.read('TrueGear/'+checksum).decode().strip()==entry['sha256']
    cmd = outer.read('Start-TrueGear.cmd')
    assert b'powershell' not in cmd.lower() and b'pwsh' not in cmd.lower()
    with zipfile.ZipFile(package) as profile:
        for path in (xr, relay):
            assert outer.read('TrueGear/openxr/'+path.split('/')[-1])==profile.read(path)
    for path in ('catalog.in', 'openxr/TF2VR_OpenXRVibrations.dll', 'openxr/truegear-openxr.json', package.name):
        assert hashlib.sha256(outer.read('TrueGear/'+path)).hexdigest().encode() in cmd
print('Local manifest, SHA-256, DLL and scripts OK')
