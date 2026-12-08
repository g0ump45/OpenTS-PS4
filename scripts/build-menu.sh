#!/usr/bin/env bash
# Compatibility entry point: the current branch builds the latest controls test.
set -euo pipefail
exec bash "$(dirname -- "$0")/build-controls.sh" "$@"
