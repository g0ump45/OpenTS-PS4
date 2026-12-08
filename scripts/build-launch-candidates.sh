#!/usr/bin/env bash
set -euo pipefail
project="$(cd -- "$(dirname -- "$0")/.." && pwd)"
if [ -f "$project/.tools/env.sh" ]; then source "$project/.tools/env.sh"; fi
: "${OO_PS4_TOOLCHAIN:?Set OO_PS4_TOOLCHAIN to the OpenOrbis SDK}"
original_sdk="$(realpath "$OO_PS4_TOOLCHAIN")"
# CMake caches the SDK include flags. Keep their alias stable across rebuilds.
ln -sfn "$original_sdk" /tmp/opents-launch-candidates-sdk
export OO_PS4_TOOLCHAIN=/tmp/opents-launch-candidates-sdk
bash "$project/scripts/build-launch-probe.sh"
for kind in startup engine; do
    frontend=ps4
    target=opents-ps4-menu
    if [ "$kind" = startup ]; then frontend=startup; target=opents-ps4-startup; fi
    cmake -S "$project/platform/$frontend" -B "$project/build/launch-native-$kind" \
      -DCMAKE_TOOLCHAIN_FILE="$project/platform/ps4/toolchain.cmake"
    cmake --build "$project/build/launch-native-$kind" --parallel "${JOBS:-4}"
    cp "$project/build/launch-native-$kind/$target.elf" "$project/build/launch-fix/$kind.elf"
    python3 "$project/scripts/package-launch-fix.py" "$kind"
done
python3 "$project/scripts/check-early-logger.py" --report launch-042-early-logger.txt \
  build/launch-fix/engine.elf build/launch-fix/startup.elf
