#!/usr/bin/env bash
set -euo pipefail
project="$(cd -- "$(dirname -- "$0")/.." && pwd)"
tools=/opt/opents-tools
export LD_LIBRARY_PATH="$tools/usr/lib/x86_64-linux-gnu:$tools/lib/x86_64-linux-gnu:$tools/usr/lib/x86_64-linux-gnu/pulseaudio"
mkdir -p "$project/build/startup-host/user" "$project/build/startup-host/usb"
"$tools/usr/lib/llvm-18/bin/clang" --sysroot="$tools" --gcc-toolchain="$tools/usr" -isystem "$tools/usr/include/x86_64-linux-gnu" -c "$project/src/logging.c" -o "$project/build/startup-host/logging.o"
"$tools/usr/lib/llvm-18/bin/clang++" --sysroot="$tools" --gcc-toolchain="$tools/usr" -stdlib=libc++ -std=c++17 -O1 -DOPENTS_PS4_HOST_TEST -isystem "$tools/usr/include/x86_64-linux-gnu" -I"$tools/usr/include/SDL2" "$project/platform/ps4/startup_check.cpp" "$project/platform/ps4/pad_input.cpp" "$project/build/startup-host/logging.o" -L"$tools/usr/lib/x86_64-linux-gnu" -Wl,--allow-shlib-undefined -lSDL2 -lm -o "$project/build/startup-host/startup"
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
export OPENTS_PS4_TEST_USER="$project/build/startup-host/user" OPENTS_PS4_LOG_USB0="$project/build/startup-host/usb"
"$project/build/startup-host/startup" --frames 850 --snapshot "$project/evidence/startup-host.bmp"
cp "$OPENTS_PS4_LOG_USB0/opents-ps4/logs/opents-ps4.log" "$project/evidence/startup-host-run.txt"
grep -q STARTUP_CHECK_AUDIO_READY "$project/evidence/startup-host-run.txt"
grep -q STARTUP_CHECK_EXIT "$project/evidence/startup-host-run.txt"
cat "$project/evidence/startup-host-run.txt"
