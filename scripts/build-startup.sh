#!/usr/bin/env bash
set -euo pipefail
export PATH=/usr/bin:/bin:/usr/sbin:/sbin
project="$(cd -- "$(dirname -- "$0")/.." && pwd)"
if [ -f "$project/.tools/env.sh" ]; then source "$project/.tools/env.sh"; fi
: "${OO_PS4_TOOLCHAIN:?Run scripts/setup-sdk.sh or set OO_PS4_TOOLCHAIN}"
# Stable alias keeps SDK paths with spaces out of compiler flags and build caches.
sdk="$(realpath "$OO_PS4_TOOLCHAIN")"
ln -sfn "$sdk" /tmp/opents-ps4-engine-sdk
export OO_PS4_TOOLCHAIN=/tmp/opents-ps4-engine-sdk
cmake -S "$project/platform/startup" -B "$project/build/startup-ps4" -DCMAKE_TOOLCHAIN_FILE="$project/platform/ps4/toolchain.cmake"
cmake --build "$project/build/startup-ps4" --parallel "${JOBS:-8}"
ulimit -c 0
python3 "$project/scripts/package-startup.py"
