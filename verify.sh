#!/bin/sh
# Linux simulations. No real game, runtime, network Player or hardware.
set -eu
: "${SQ:?Set SQ to the stock Squirrel 3.2 interpreter}"
python3 openxr_headers.py
g++ -std=c++17 -Wall -Wextra -pthread -Itests/mock -Isrc tests/worker.cpp src/haptics.cpp -o build/test
g++ -std=c++17 -Wall -Wextra -pthread -Itests/mock -Isrc -Ibuild/include tests/controller.cpp src/haptics.cpp src/controller.cpp openxr/controller.cpp -o build/controller-test
g++ -std=c++17 -Wall -Wextra -Isrc tests/pulses.cpp -o build/pulses
build/pulses
python3 tests/check.py --isolated
sh tests/loader/test.sh
sh tests/plugin.sh
python3 tests/script_events.py "$SQ"
python3 tests/coverage.py

python3 tests/events_210.py "$SQ"
