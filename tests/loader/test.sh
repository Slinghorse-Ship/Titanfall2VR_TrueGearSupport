#!/bin/sh
# Linux only. The temporary directory intentionally contains no Player plugin.
set -eu
root=$(mktemp -d)
trap 'rm -rf -- "$root"' EXIT
layer="$root/mods/Titanfall2VR_truegear/openxr"
mkdir -p "$layer"
cp installer/truegear-openxr.json "$layer"
g++ -std=c++17 -fPIC -shared -Ibuild/include tests/loader/runtime.cpp -o "$root/runtime.so"
g++ -std=c++17 -fPIC -shared -Ibuild/include -Itests/mock openxr/controller.cpp tests/loader/mock_game.cpp -o "$layer/TF2VR_OpenXRVibrations.dll"
g++ -std=c++17 -Ibuild/include tests/loader/app.cpp -ldl -l:libopenxr_loader.so.1 -o "$root/app"
echo '{"file_format_version":"1.0.0","runtime":{"library_path":"./runtime.so"}}' > "$root/runtime.json"
XR_RUNTIME_JSON="$root/runtime.json" XR_API_LAYER_PATH="$layer" XR_ENABLE_API_LAYERS=XR_APILAYER_TF2VR_truegear "$root/app" "$layer/TF2VR_OpenXRVibrations.dll"
echo 'OpenXR loader: early exit, deferred binding, both unload orders and restart OK'
