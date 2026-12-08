#!/usr/bin/env bash
set -euo pipefail
project="$(cd -- "$(dirname -- "$0")/.." && pwd)"
: "${OO_PS4_TOOLCHAIN:?Set OO_PS4_TOOLCHAIN to the OpenOrbis SDK}"
sdk="$(realpath "$OO_PS4_TOOLCHAIN")"
out="$project/build/screen-probe"
mkdir -p "$out"
clang-18 --target=x86_64-pc-freebsd12-elf -std=c11 -O1 -fPIC -fno-builtin -fno-stack-protector -funwind-tables \
  -isysroot "$sdk" -isystem "$sdk/include" -c "$project/platform/launch/screen_probe.c" -o "$out/probe.o"
clang-18 --target=x86_64-pc-freebsd12-elf -std=c11 -O1 -fPIC -fno-builtin -fno-stack-protector -funwind-tables \
  -isysroot "$sdk" -isystem "$sdk/include" -c "$project/platform/launch/path_screen.c" -o "$out/screen.o"
# Rename only the entry symbol in a build-local copy. Never edit the installed SDK.
objcopy --redefine-sym _start=ot_sdk_start "$sdk/lib/crt1.o" "$out/probe-crt1.o"
# Match the SDK sample's direct ld.lld invocation; no compiler-added interpreter.
ld.lld-18 -m elf_x86_64 -pie --entry=ot_launch_entry --script "$sdk/link.x" --eh-frame-hdr \
  -L"$sdk/lib" "$out/probe.o" "$out/screen.o" -lSceVideoOut -lc -lkernel "$out/probe-crt1.o" -o "$out/probe.elf"
python3 "$project/scripts/package-screen-probe.py" probe
