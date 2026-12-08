#!/usr/bin/env bash
set -eu
work="$(cd -- "$(dirname -- "$0")" && pwd)"
project="$work/.."
tools=/opt/opents-tools
export PATH="$tools/usr/bin:/usr/bin:/bin"
export LD_LIBRARY_PATH="$tools/usr/lib/x86_64-linux-gnu:$tools/lib/x86_64-linux-gnu:$tools/usr/lib/x86_64-linux-gnu/pulseaudio"
export PKG_CONFIG_SYSROOT_DIR="$tools"
export PKG_CONFIG_LIBDIR="$tools/usr/lib/x86_64-linux-gnu/pkgconfig:$tools/usr/share/pkgconfig"
cmake=/opt/cmake-3.31.6-linux-x86_64/bin/cmake
"$cmake" -S "$project/platform/ps4" -B "$project/build/menu-host" -DOPENTS_PS4_HOST_TEST=ON \
 -DCMAKE_C_COMPILER="$tools/usr/lib/llvm-18/bin/clang" -DCMAKE_CXX_COMPILER="$tools/usr/lib/llvm-18/bin/clang++" \
 "-DCMAKE_C_FLAGS=--sysroot=$tools --gcc-toolchain=$tools/usr -isystem $tools/usr/include/x86_64-linux-gnu" \
 "-DCMAKE_CXX_FLAGS=--sysroot=$tools --gcc-toolchain=$tools/usr -stdlib=libc++ -isystem $tools/usr/include/x86_64-linux-gnu" \
 "-DCMAKE_EXE_LINKER_FLAGS=-L$tools/usr/lib/x86_64-linux-gnu -Wl,--allow-shlib-undefined" > "$project/evidence/menu-host-configure.txt" 2>&1 || { tail -30 "$project/evidence/menu-host-configure.txt";exit 1; }
"$cmake" --build "$project/build/menu-host" --parallel 8 -- -k > "$project/evidence/menu-host-build.txt" 2>&1 || true
python3 - "$project/evidence/menu-host-build.txt" <<'PY'
import re,sys
s=open(sys.argv[1]).read()
errors=[l for l in s.splitlines() if re.search(r'(fatal )?error:|undefined (reference|symbol)',l)]
print('HOST ERRORS',len(errors));print('\n'.join(dict.fromkeys(errors))[:9000]);print('\n'.join(s.splitlines()[-4:]))
PY
