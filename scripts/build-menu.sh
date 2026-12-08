#!/usr/bin/env bash
# Compatibility entry point: the current branch builds the latest play test.
set -euo pipefail
exec bash "$(dirname -- "$0")/build-playtest.sh" "$@"
