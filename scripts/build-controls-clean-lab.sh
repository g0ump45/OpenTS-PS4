#!/usr/bin/env bash
set -euo pipefail
mode="${1:?host or native}"
work="$(cd -- "$(dirname -- "$0")" && pwd)"
project="$work/.."
lab="$project/../ps4-work"
scratch=/tmp/opents-controls-clean
mkdir -p "$scratch/source" "$scratch/build"
# Linux-local source/build avoids very slow dependency traversal on the shared Windows mount.
tar -C "$project" -cf - engine platform src | tar -C "$scratch/source" -xf -
python3 - "$project" "$scratch/source" "$mode" <<'PY'
import hashlib,json,pathlib,sys
project,source=map(pathlib.Path,sys.argv[1:3]);mode=sys.argv[3]
manifest=json.loads((project/'evidence/controls-build-source-manifest.json').read_text())
for item in manifest:
 assert hashlib.sha256((source/item['path']).read_bytes()).hexdigest()==item['sha256'],item['path']
(project/f'evidence/controls-{mode}-snapshot.txt').write_text(f'PASS {len(manifest)} copied source files match the retained SHA256 manifest; clean Linux-local build\n')
PY
export GIT_DIR="$project/.git" GIT_WORK_TREE="$project"
if [ "$mode" = host ]; then
 tools=/opt/opents-tools
 export PATH="$tools/usr/bin:/usr/bin:/bin"
 export LD_LIBRARY_PATH="$tools/usr/lib/x86_64-linux-gnu:$tools/lib/x86_64-linux-gnu:$tools/usr/lib/x86_64-linux-gnu/pulseaudio"
 export PKG_CONFIG_SYSROOT_DIR="$tools"
 export PKG_CONFIG_LIBDIR="$tools/usr/lib/x86_64-linux-gnu/pkgconfig:$tools/usr/share/pkgconfig"
 cmake=/opt/cmake-3.31.6-linux-x86_64/bin/cmake
 "$cmake" -S "$scratch/source/platform/ps4" -B "$scratch/build" -DOPENTS_PS4_HOST_TEST=ON \
 -DCMAKE_C_COMPILER="$tools/usr/lib/llvm-18/bin/clang" -DCMAKE_CXX_COMPILER="$tools/usr/lib/llvm-18/bin/clang++" \
 "-DCMAKE_C_FLAGS=--sysroot=$tools --gcc-toolchain=$tools/usr -isystem $tools/usr/include/x86_64-linux-gnu" \
 "-DCMAKE_CXX_FLAGS=--sysroot=$tools --gcc-toolchain=$tools/usr -stdlib=libc++ -isystem $tools/usr/include/x86_64-linux-gnu" \
 "-DCMAKE_EXE_LINKER_FLAGS=-L$tools/usr/lib/x86_64-linux-gnu -Wl,--allow-shlib-undefined" > "$project/evidence/controls-host-configure.txt" 2>&1
 "$cmake" --build "$scratch/build" --parallel 4 > "$project/evidence/controls-host-build.txt" 2>&1 || { tail -50 "$project/evidence/controls-host-build.txt";exit 1; }
 cp "$scratch/build/opents-ps4-menu" "$project/build/menu-host/opents-ps4-menu"
else
 export PATH=/usr/bin:/bin:/usr/sbin:/sbin
 original_sdk="$lab/OpenOrbis/PS4Toolchain"
 mkdir -p "$scratch/sdk"
 cp -a "$original_sdk/include" "$original_sdk/lib" "$original_sdk/link.x" "$scratch/sdk/"
 export OO_PS4_TOOLCHAIN="$scratch/sdk"
 export LD_LIBRARY_PATH="$lab/compat/usr/lib/x86_64-linux-gnu"
 cmake -S "$scratch/source/platform/ps4" -B "$scratch/build" -DCMAKE_TOOLCHAIN_FILE="$scratch/source/platform/ps4/toolchain.cmake" > "$project/evidence/controls-native-configure.txt" 2>&1
 cmake --build "$scratch/build" --parallel 4 > "$project/evidence/controls-native-build.txt" 2>&1 || { tail -50 "$project/evidence/controls-native-build.txt";exit 1; }
 cp "$scratch/build/opents-ps4-menu.elf" "$project/build/menu-ps4/opents-ps4-menu.elf"
 export OO_PS4_TOOLCHAIN="$original_sdk"
 python3 "$project/scripts/package-controls.py"
fi
tail -8 "$project/evidence/controls-$mode-build.txt"
