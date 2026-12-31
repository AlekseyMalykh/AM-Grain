#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
host=${AM_HOST_SRC:-../am-mod-branches/programs-banks/out/atlas5/public/sd-mod-session/src}
mkdir -p build
flags=(-std=c++17 -O2 -Wall -Wextra -Werror)
g++ "${flags[@]}" -fPIC -shared -fvisibility=hidden -Iinclude src/plugin.cpp -o build/am-grain-x86_64.so
aarch64-linux-gnu-g++ "${flags[@]}" -fPIC -shared -fvisibility=hidden -Iinclude src/plugin.cpp -o build/am-grain-arm64.so
g++ -std=c++17 -O1 -g -I"$host" tests/check_host.cpp "$host/external_plugin.cc" -ldl -pthread -o build/check-host
./build/check-host "$PWD/build/am-grain-x86_64.so" "$PWD/build/preview.ppm"
aarch64-linux-gnu-g++ -std=c++17 -O1 -g -I"$host" tests/check_host.cpp "$host/external_plugin.cc" -ldl -pthread -o build/check-arm
qemu-aarch64 -L /home/user/mpc-rootfs-user-20260808 ./build/check-arm "$PWD/build/am-grain-arm64.so" "$PWD/build/preview-arm.ppm"
