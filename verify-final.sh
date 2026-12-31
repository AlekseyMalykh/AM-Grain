#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
flags=(-std=c++17 -O2 -Wall -Wextra -Werror)
g++ "${flags[@]}" -fPIC -shared -fvisibility=hidden -Iinclude src/plugin.cpp -o build/am-grain-x86_64.so
aarch64-linux-gnu-g++ "${flags[@]}" -fPIC -shared -fvisibility=hidden -Iinclude src/plugin.cpp -o build/am-grain-arm64.so
./build/check-host "$PWD/build/am-grain-x86_64.so" "$PWD/build/preview.ppm"
for suite in engine modes quality motion; do
  aarch64-linux-gnu-g++ "${flags[@]}" -Isrc -Iinclude "tests/check_$suite.cpp" -o "build/check-$suite-arm"
done
for sysroot in /home/user/mpc-rootfs-user-20260808 /home/user/fw14/rootfs; do
  echo "Target $sysroot"
  qemu-aarch64 -L "$sysroot" ./build/check-engine-arm
  qemu-aarch64 -L "$sysroot" ./build/check-modes-arm
  qemu-aarch64 -L "$sysroot" ./build/check-quality-arm
  qemu-aarch64 -L "$sysroot" ./build/check-motion-arm
  qemu-aarch64 -L "$sysroot" ./build/check-arm "$PWD/build/am-grain-arm64.so" "$PWD/build/preview-arm.ppm"
  probe=${AM_PROBE:-../am-mod-branches/r34-rc3-device-fixes/out/r34-rc3/checks/external-plugin-probe}
  qemu-aarch64 -L "$sysroot" "$probe" vst2 "$PWD/build/am-grain-arm64.so" "$PWD/build/probe-$(basename "$(dirname "$sysroot")").json"
done
g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fPIC -shared -Iinclude src/plugin.cpp -o build/am-grain-san.so
./build/check-engine
./build/check-san "$PWD/build/am-grain-san.so" "$PWD/build/preview-san.ppm"
