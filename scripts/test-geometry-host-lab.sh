#!/usr/bin/env bash
set -euo pipefail
work="$(cd -- "$(dirname -- "$0")" && pwd)"
project="$work/.."
tools=/opt/opents-tools
export LD_LIBRARY_PATH="$tools/usr/lib/x86_64-linux-gnu:$tools/lib/x86_64-linux-gnu:$tools/usr/lib/x86_64-linux-gnu/pulseaudio"
mkdir -p "$project/build/geometry-test"
"$tools/usr/lib/llvm-18/bin/clang++" -std=c++20 -fms-extensions --sysroot="$tools" --gcc-toolchain="$tools/usr" -stdlib=libc++ -isystem "$tools/usr/include/x86_64-linux-gnu" -DOPENTS_PS4 -I"$project/engine/code" "$project/tests/geometry_test.cpp" -L"$tools/usr/lib/x86_64-linux-gnu" -lm -o "$project/build/geometry-test/geometry-test" > "$project/evidence/controls-geometry-build.txt" 2>&1
"$project/build/geometry-test/geometry-test" > "$project/evidence/controls-geometry-run.txt" 2>&1
cat "$project/evidence/controls-geometry-run.txt"
