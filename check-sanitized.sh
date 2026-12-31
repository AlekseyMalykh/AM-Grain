#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
host=${AM_HOST_SRC:-../am-mod-branches/programs-banks/out/atlas5/public/sd-mod-session/src}
g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -Iinclude -Isrc tests/check_engine.cpp -o build/check-engine
./build/check-engine
g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc tests/check_modes.cpp -o build/check-modes-san
./build/check-modes-san
g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc tests/check_quality.cpp -o build/check-quality-san
./build/check-quality-san
g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc tests/check_motion.cpp -o build/check-motion-san
./build/check-motion-san
g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fPIC -shared -Iinclude src/plugin.cpp -o build/am-grain-san.so
g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -I"$host" tests/check_host.cpp "$host/external_plugin.cc" -ldl -pthread -o build/check-san
./build/check-san "$PWD/build/am-grain-san.so" "$PWD/build/preview-san.ppm"
