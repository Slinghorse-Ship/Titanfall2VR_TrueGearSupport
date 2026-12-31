#!/bin/sh
set -eu
python3 integrate.py "$1" "$2"
python3 openxr_headers.py
x86_64-w64-mingw32-gcc -std=c++17 -DNOMINMAX -DWIN32_LEAN_AND_MEAN -shared -static -fno-exceptions -fno-rtti -O2 -Ibuild/include openxr/controller.cpp -o build/TF2VR_OpenXRVibrations.dll
x86_64-w64-mingw32-g++ -DTG_ROUTING -std=c++17 -DNOMINMAX -shared -static -O2 -Ibuild/include src/*.cpp -lwinhttp -o build/Titanfall2VR_truegear.dll
python3 package.py
