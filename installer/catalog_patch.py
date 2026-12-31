"""Generate a review-only diff for CircuitLord's v4 catalog. No network access."""
import argparse
import difflib
import hashlib
import json
from pathlib import Path
import re
import zipfile

ADDON = "Titanfall2VR_truegear"
REPO = "https://github.com/Slinghorse-Ship/Titanfall2VR_TrueGearSupport"


def entry_for(package):
    if package.name != ADDON + ".zip":
        raise ValueError("Use the profile ZIP, not the launcher kit or a source archive")
    prefix = f"mods/{ADDON}/"
    with zipfile.ZipFile(package) as archive:
        meta = json.loads(archive.read(prefix + "mod.json"))
        version = meta["Version"]
        if meta["Name"] != ADDON or not re.fullmatch(r"\d+\.\d+\.\d+", version):
            raise ValueError("Unexpected addon name or version")
        expected = {
            "plugins/" + ADDON + ".dll", prefix + "mod.json",
            prefix + "openxr/TF2VR_OpenXRVibrations.dll", prefix + "openxr/truegear-openxr.json",
            prefix + "Northstar-LICENSE.txt",
        }
        if version=='0.2.10':
            expected.update(prefix+s for s in ('TrueGear-LICENSE.txt','JSON-LICENSE.txt','titanfall2-truegear.json'))
            expected.update(prefix+'mod/scripts/vscripts/'+s for s in (
                'tf2vr_pickups.gnut','tf2vr_eye_case.gnut','weapons/_vortex.nut','weapons/_particle_wall.gnut',
                'weapons/mp_titanweapon_heat_shield.nut','weapons/mp_titanability_basic_block.nut','weapons/mp_titanweapon_vortex_shield.nut'))
        for script in meta["Scripts"]:
            if not re.fullmatch(r"(?:tf2vr_[a-z0-9_]+\.nut|tg_events_hands\.gnut|tg_events_titan_shields\.nut)", script["Path"]):
                raise ValueError("Invalid script path")
            expected.add(prefix + "mod/scripts/vscripts/" + script["Path"])
        names = archive.namelist()
        if len(names) != len(expected) or set(names) != expected or archive.testzip():
            raise ValueError("Unexpected or corrupt profile contents")
    data = package.read_bytes()
    return dict(id=ADDON, name="TrueGear Support", author="Slinghorse-Ship",
                version=version, url=f"{REPO}/releases/download/v{version}/{package.name}",
                sha256=hashlib.sha256(data).hexdigest(), size=len(data), repository=REPO)


def make_patch(source, entry):
    original = json.loads(source)
    if original.get("schemaVersion") != 4 or not isinstance(original.get("titanfall2addons"), list):
        raise ValueError("Expected CircuitLord manifest v4")
    addons = original["titanfall2addons"]
    if any(item["id"] == ADDON for item in addons):
        raise ValueError("TrueGear is already listed")
    # Keep unrelated formatting intact. Verify the parsed result before writing a diff.
    marker = re.search(r'"titanfall2addons"\s*:\s*', source)
    start = marker.end()
    _, end = json.JSONDecoder().raw_decode(source, start)
    body = source[start:end-1].rstrip()
    addition = "\n".join("    " + line for line in json.dumps(entry, indent=2).splitlines())
    revised = source[:start] + body + ("," if addons else "") + "\n" + addition + "\n  " + source[end-1:]
    addons.append(entry)
    if json.loads(revised) != original:
        raise ValueError("Unexpected catalog changes")
    return "".join(difflib.unified_diff(source.splitlines(True), revised.splitlines(True),
                                        "a/manifest-v4.json", "b/manifest-v4.json"))


if __name__ == "__main__":
    args = argparse.ArgumentParser(description=__doc__)
    for key in ("manifest", "package", "output"):
        args.add_argument(key, type=Path)
    options = args.parse_args()
    entry = entry_for(options.package)
    diff = make_patch(options.manifest.read_text(encoding="utf-8"), entry)
    with options.output.open("x", encoding="utf-8", newline="\n") as out:
        out.write(diff)
    print("Draft only. Verify the published asset before submitting.", entry["sha256"])
