"""Prepare a Windows CMD launcher for an exact, local CircuitLord add-on ZIP."""
import hashlib
import json
from pathlib import Path
import zipfile

from installer.catalog_patch import ADDON, entry_for


def render(package, base):
    catalog = json.loads(base)
    if catalog.get("schemaVersion") != 4 or not isinstance(catalog.get("titanfall2addons"), list):
        raise ValueError("Expected CircuitLord manifest v4")
    addons = catalog["titanfall2addons"]
    if any(item["id"] == ADDON for item in addons):
        raise ValueError("TrueGear is already listed")
    entry = entry_for(package)
    entry["url"] = "@LOCAL_ZIP@"
    addons.append(entry)
    # A standalone placeholder line avoids interpreting any downloaded text as commands.
    data = json.dumps(catalog, indent=2, ensure_ascii=True)
    if data.count('"@LOCAL_ZIP@"') != 1 or max(map(len, data.splitlines())) > 7500:
        raise ValueError("Unsupported catalog contents")
    data = data.replace('"@LOCAL_ZIP@"', '\n@\n').replace('\n', '\r\n').encode('ascii')
    cmd = Path(__file__).with_name("Start-TrueGear.cmd").read_text(encoding="ascii")
    folder = f"mods/{ADDON}/openxr/"
    with zipfile.ZipFile(package) as archive:
        for token, binary in {
            "CATALOG": data, "ARCHIVE": package.read_bytes(),
            "BRIDGE": archive.read(folder+"TF2VR_OpenXRVibrations.dll"),
            "LAYER": archive.read(folder+"truegear-openxr.json"),
        }.items():
            cmd = cmd.replace(f"@{token}@", hashlib.sha256(binary).hexdigest())
    return cmd.replace("\n","\r\n").encode("ascii"), data

def build_kit(package, catalog=None):
    """Package one entry point. Use a fresh upstream snapshot on release builds."""
    from urllib.request import urlopen
    if catalog is None:
        url = "https://raw.githubusercontent.com/CircuitLord/CircuitLordVRModInstaller/main/manifest-v4.json"
        with urlopen(url, timeout=30) as response:
            catalog = response.read()
    cmd, template = render(package, catalog)
    root = Path(__file__).resolve().parents[1]
    output = package.parent.parent / 'TrueGear-Support.zip'
    with zipfile.ZipFile(package) as profile, zipfile.ZipFile(output, 'w', zipfile.ZIP_DEFLATED) as kit:
        kit.writestr('Start-TrueGear.cmd', cmd)
        kit.writestr('TrueGear/catalog.in', template)
        # Reuse the exact layer that ships in the profile. It must be readable
        # before CircuitLord has installed or updated any game files.
        for file in ('TF2VR_OpenXRVibrations.dll', 'truegear-openxr.json'):
            kit.writestr('TrueGear/openxr/'+file, profile.read(f'mods/{ADDON}/openxr/'+file))
        for file in (package, package.with_suffix('.zip.sha256'), root/'README.md',
                     root/'CREDITS.md', root/'PATTERNS.md', root/'Northstar-LICENSE.txt'):
            kit.write(file, 'TrueGear/'+file.name)
