#!/usr/bin/env bash
set -euo pipefail
work="$(cd -- "$(dirname -- "$0")" && pwd)"
project="$work/.."
tools=/opt/opents-tools
export PATH="$tools/usr/bin:/usr/bin:/bin"
export LD_LIBRARY_PATH="$tools/usr/lib/x86_64-linux-gnu:$tools/lib/x86_64-linux-gnu:$tools/usr/lib/x86_64-linux-gnu/pulseaudio"
mkdir -p "$project/build/pad-test"
"$tools/usr/lib/llvm-18/bin/clang++" -std=c++20 --sysroot="$tools" --gcc-toolchain="$tools/usr" -stdlib=libc++ -isystem "$tools/usr/include/x86_64-linux-gnu" -I"$tools/usr/include" -I"$tools/usr/include/SDL2" -I"$project/platform/ps4" -DOPENTS_PS4_HOST_TEST \
 "$project/tests/pad_input_test.cpp" "$project/platform/ps4/pad_input.cpp" -L"$tools/usr/lib/x86_64-linux-gnu" -Wl,--allow-shlib-undefined -lSDL2 -pthread -lm -o "$project/build/pad-test/pad-test" > "$project/evidence/controls-pad-unit-build.txt" 2>&1
"$project/build/pad-test/pad-test" > "$project/evidence/controls-pad-unit-run.txt" 2>&1
# Compile the actual native transport, substituting only the external OS calls.
sdk="$project/../ps4-work/OpenOrbis/PS4Toolchain"
"$tools/usr/lib/llvm-18/bin/clang++" -std=c++20 --sysroot="$tools" --gcc-toolchain="$tools/usr" -stdlib=libc++ -isystem "$tools/usr/include/x86_64-linux-gnu" -I"$tools/usr/include" -I"$tools/usr/include/SDL2" -I"$project/platform/ps4" -idirafter "$sdk/include" \
 "$project/tests/pad_orbis_test.cpp" "$project/platform/ps4/pad_input.cpp" -L"$tools/usr/lib/x86_64-linux-gnu" -Wl,--allow-shlib-undefined -lSDL2 -pthread -lm -o "$project/build/pad-test/pad-orbis-test" >> "$project/evidence/controls-pad-unit-build.txt" 2>&1
"$project/build/pad-test/pad-orbis-test" >> "$project/evidence/controls-pad-unit-run.txt" 2>&1
cat "$project/evidence/controls-pad-unit-run.txt"
