#!/usr/bin/env bash
set -euo pipefail
ulimit -c 0
project="$(cd -- "$(dirname -- "$0")/.." && pwd)"
tools=/opt/opents-tools
export LD_LIBRARY_PATH="$tools/usr/lib/x86_64-linux-gnu:$tools/lib/x86_64-linux-gnu:$tools/usr/lib/x86_64-linux-gnu/pulseaudio"
export SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=dummy
export OPENTS_PS4_TEST_DATA=/opt/opents-multiplayer-data
export OPENTS_PS4_TEST_USER="$project/build/engine-048-user"
export OPENTS_PS4_LOG_USB0="$project/build/engine-048-usb"
mkdir -p "$OPENTS_PS4_TEST_USER" "$OPENTS_PS4_LOG_USB0/opents-ps4"
export OPENTS_PS4_MENU_TEST_FRAMES=1 OPENTS_PS4_TEST_SELECT_TS=1
export OPENTS_PS4_SNAPSHOT="$project/build/engine-048-main-menu.bmp"
unset OPENTS_PS4_AUTOPLAY OPENTS_PS4_CAMPAIGN_TEST OPENTS_PS4_CONTROLLER_TEST
timeout -k 5 180 "$project/build/menu-host/opents-ps4-menu" > "$project/evidence/engine-048-menu-console.txt" 2>&1
cp "$OPENTS_PS4_LOG_USB0/opents-ps4/logs/opents-ps4.log" "$project/evidence/engine-048-menu-run.txt"
grep -q 'PS4_ENGINE_START 0.4.8' "$project/evidence/engine-048-menu-run.txt"
grep -q 'PS4_MENU_FRAME_PRESENTED' "$project/evidence/engine-048-menu-run.txt"
grep -q 'PS4_HOST_MENU_CHECK frames=1' "$project/evidence/engine-048-menu-run.txt"
tail -25 "$project/evidence/engine-048-menu-run.txt"
