"""Fetch only the three Khronos OpenXR-SDK 1.1.59 build headers, not a runtime."""
from hashlib import sha256
from pathlib import Path
from urllib.request import urlopen

commit = "e5df31de6c15b4900aee3092273194e51282000d"
root = Path(__file__).resolve().parent / "build/include/openxr"
root.mkdir(exist_ok=True, parents=True)
for name, digest in {
    "openxr_loader_negotiation.h": "7644950c7ca7fbeff2498c945b808836ec1d146630f823c7a18843bc1b2ce97b",
    "openxr_platform_defines.h": "a458ba5777415f2de518fdcdcc87fcf8651ba0468c9f69a101378672aad80946",
    "openxr.h": "e508e36198216606a3f0aeb318a9ef7fab0b6e8f7070fd68cabfe865c60ac7f1",
}.items():
    dest = root / name
    if dest.exists() and sha256(dest.read_bytes()).hexdigest() == digest:
        continue
    url = f"https://raw.githubusercontent.com/KhronosGroup/OpenXR-SDK/{commit}/include/openxr/{name}"
    with urlopen(url, timeout=30) as response:
        data = response.read()
    if sha256(data).hexdigest() != digest:
        raise ValueError(f"{name} did not match the published source")
    dest.write_bytes(data)
print("OpenXR 1.1.59 headers verified")
