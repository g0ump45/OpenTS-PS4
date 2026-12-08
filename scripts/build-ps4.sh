#!/usr/bin/env bash
set -euo pipefail
project="$(cd -- "$(dirname -- "$0")/.." && pwd)"
if [ -f "$project/.tools/env.sh" ]; then source "$project/.tools/env.sh"; fi
: "${OO_PS4_TOOLCHAIN:?Run scripts/setup-sdk.sh or set OO_PS4_TOOLCHAIN}"
# OpenOrbis Makefiles require paths without spaces. Use temporary aliases only.
aliases="$(mktemp -d /tmp/opents-ps4-build.XXXXXX)"
trap 'rm -f "$aliases/project" "$aliases/sdk"; rmdir "$aliases"' EXIT
ln -s "$project" "$aliases/project"
ln -s "$OO_PS4_TOOLCHAIN" "$aliases/sdk"
export OO_PS4_TOOLCHAIN="$aliases/sdk"
export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1
ulimit -c 0
cd "$aliases/project"
make CC="${PS4_CC:-clang-18}" LD="${PS4_LD:-ld.lld-18}" "$@"
