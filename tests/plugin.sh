#!/bin/sh
set -eu
g++ -std=c++17 -Wall -Wextra -pthread -Itests/mock -Isrc tests/plugin.cpp src/haptics.cpp src/controller.cpp src/log.cpp -o build/plugin-test
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
LOCALAPPDATA="$work" TRUEGEAR_TRACE=1 ./build/plugin-test > "$work/data"
python3 report.py "$work/TF2VR-TrueGear/Logs/previous.log" > "$work/readout"
grep -q 'Sent 3 including' "$work/readout"
grep -q '1  unknown' "$work/readout"
grep -q '2  player_jump' "$work/readout"
echo 'Plugin, VM lifetime, death/reset deduplication, logging, opt-out, rotation and report OK'
printf '%s\n' '12 probe client ability possible mapped=' '20 Shake sent controller_r' '490 probe client projectile_end late' > "$work/frame.log"
python3 report.py "$work/frame.log" > "$work/timing"
grep -q 'controller_r  ability possible' "$work/timing"
! grep -q 'projectile_end late' "$work/timing"
