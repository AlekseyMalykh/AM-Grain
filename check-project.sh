#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
host=${AM_HOST_SRC:-../am-mod-branches/programs-banks/out/atlas5/public/sd-mod-session/src}
probe=${AM_PROBE:-../am-mod-branches/r34-rc3-device-fixes/out/r34-rc3/checks/external-plugin-probe}
mkdir -p build
g++ -std=c++17 -O1 -ffunction-sections -fdata-sections -Wl,--gc-sections -I"$host" tests/check_loop.cpp "$host"/external_plugin{,_skin}.cc -pthread -ldl -o build/check-loop
build/check-loop "$PWD/build/am-grain-x86_64.so"
objects=()
for name in mixer_model fx_chain fx_catalog fx_own compressor_dsp fx_eq; do
 gcc -std=c11 -O1 -ffunction-sections -fdata-sections -I"$host" -c "$host/$name.c" -o "build/project-$name.o"
 objects+=("build/project-$name.o")
done
g++ -std=c++17 -O0 -ffunction-sections -fdata-sections -Wl,--gc-sections -I"$host" tests/check_project.cpp "$host"/external_plugin{_runtime,_catalog,_wire,}.cc "${objects[@]}" -pthread -ldl -o build/check-project
dir=$(mktemp -d)
trap 'python3 -c "import shutil,sys;shutil.rmtree(sys.argv[1])" "$dir"' EXIT
for zip in "${GRAIN_PREVIOUS:-dist/AM-Grain-0.2.0-mpc-arm64.zip}" dist/AM-Grain-0.4.0-mpc-arm64.zip; do
 python3 -m zipfile -e "$zip" "$dir/card"
done
for action in save restore; do
 build/check-project "$dir/card" "$dir/cache-$action" /home/user/fw14/rootfs "$probe" "$action" "$dir/state.json"
done
