#!/usr/bin/env bash
# Representative compatibility probes, not a full engine build.
set -eu
project="$(cd -- "$(dirname -- "$0")/.." && pwd)"
if [ -f "$project/.tools/env.sh" ]; then source "$project/.tools/env.sh"; fi
: "${OO_PS4_TOOLCHAIN:?Set OO_PS4_TOOLCHAIN or run setup-sdk.sh}"
sdk="$OO_PS4_TOOLCHAIN"
cd "$project"
mkdir -p build/probes evidence
flags=(--target=x86_64-pc-freebsd12-elf -std=c++20 -fsyntax-only -fms-extensions -fsigned-char -DOPENTS_PORTMASTER -isysroot "$sdk" -isystem "$sdk/include" -isystem "$sdk/include/c++/v1" -I"$sdk/include/SDL2" -Iengine/code -Iengine/thirdparty/miniaudio -Iengine/thirdparty/lzo/include -Iengine/platform/portmaster)
: > evidence/engine-audit.txt
for src in engine/code/portmaster_main.cpp engine/code/portmaster_network.cpp engine/code/audio/audiodevice_ma.cpp; do
    echo "PROBE $src (existing Linux platform, not a PS4 engine target)" >> evidence/engine-audit.txt
    clang++-18 "${flags[@]}" -ferror-limit=4 "$src" >> evidence/engine-audit.txt 2>&1 && echo PASS >> evidence/engine-audit.txt || echo BLOCKED >> evidence/engine-audit.txt
done
for src in engine/platform/portmaster/video.c engine/thirdparty/lzo/src/*.c; do
    echo "C PROBE $src" >> evidence/engine-audit.txt
    clang-18 --target=x86_64-pc-freebsd12-elf -std=c11 -fPIC -c -isysroot "$sdk" -isystem "$sdk/include" -I"$sdk/include/SDL2" -Iengine/thirdparty/lzo/include -Iengine/thirdparty/lzo/src "$src" -o "build/probes/$(basename "$src").o" >> evidence/engine-audit.txt 2>&1 && echo PASS >> evidence/engine-audit.txt || echo BLOCKED >> evidence/engine-audit.txt
done
cat evidence/engine-audit.txt
