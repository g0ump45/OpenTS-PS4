#!/usr/bin/env bash
set -euo pipefail
ulimit -c 0
work="$(cd -- "$(dirname -- "$0")" && pwd)"
cd "$work/.."
export LD_LIBRARY_PATH=/opt/opents-tools/usr/lib/x86_64-linux-gnu:/opt/opents-tools/lib/x86_64-linux-gnu:/opt/opents-tools/usr/lib/x86_64-linux-gnu/pulseaudio
mkdir -p build/host/fixture
printf 'test fixture - not game data' > build/host/fixture/TIBSUN.MIX
printf 'test fixture - not game data' > build/host/fixture/local.mix
inc=(-I/opt/opents-tools/usr/include -I/opt/opents-tools/usr/include/SDL2 -I/opt/opents-tools/usr/include/x86_64-linux-gnu)
clang -std=c11 -D_DEFAULT_SOURCE -Wall -Wextra -Isrc tests/platform_test.c src/platform.c -o build/host/platform-test
build/host/platform-test > evidence/platform-test.txt
clang -std=c11 -Wall -Wextra "${inc[@]}" src/logging.c src/main.c src/platform.c -L/opt/opents-tools/usr/lib/x86_64-linux-gnu -Wl,--allow-shlib-undefined -lSDL2 -o build/host/opents-ps4-boot
SDL_VIDEODRIVER=dummy build/host/opents-ps4-boot --frames 5 > evidence/host-smoke.txt 2>&1
clang -std=c11 -Wall -Wextra "${inc[@]}" -Dmain=ot_boot_main -c src/main.c -o build/host/main-test.o
clang -std=c11 -Wall -Wextra "${inc[@]}" tests/virtual_input.c build/host/main-test.o src/logging.c src/platform.c -L/opt/opents-tools/usr/lib/x86_64-linux-gnu -Wl,--allow-shlib-undefined -lSDL2 -o build/host/virtual-input
SDL_VIDEODRIVER=dummy build/host/virtual-input > evidence/virtual-input.txt 2>&1
grep -q 'INPUT BUTTON 0 DOWN' evidence/virtual-input.txt
grep -q 'data_mask=3' evidence/virtual-input.txt
cat evidence/platform-test.txt evidence/host-smoke.txt evidence/virtual-input.txt
