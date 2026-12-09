#!/usr/bin/env bash
set -euo pipefail
project="$(cd -- "$(dirname -- "$0")/.." && pwd)"
if [ -f "$project/.tools/env.sh" ]; then source "$project/.tools/env.sh"; fi
: "${OO_PS4_TOOLCHAIN:?Set OO_PS4_TOOLCHAIN to the OpenOrbis SDK}"
original_sdk="$(realpath "$OO_PS4_TOOLCHAIN")"
# CMake caches the SDK include flags. Keep their alias stable across rebuilds.
ln -sfn "$original_sdk" /tmp/opents-launch-candidates-sdk
export OO_PS4_TOOLCHAIN=/tmp/opents-launch-candidates-sdk
cmake -S "$project/platform/ps4" -B "$project/build/engine-051-native" \
  -DCMAKE_TOOLCHAIN_FILE="$project/platform/ps4/toolchain.cmake"
cmake --build "$project/build/engine-051-native" --parallel "${JOBS:-4}"
mkdir -p "$project/build/engine-051"
cp "$project/build/engine-051-native/opents-ps4-menu.elf" "$project/build/engine-051/engine.elf"
python3 "$project/scripts/package-network-051.py"
python3 "$project/scripts/check-early-logger.py" --report engine-051-early-logger.txt build/engine-051/engine.elf
