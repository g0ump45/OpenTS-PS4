#!/usr/bin/env bash
set -eu
work="$(cd -- "$(dirname -- "$0")" && pwd)"
project="$(cd "$work/.." && pwd)"
tools=/opt/opents-tools
export PATH="$tools/usr/bin:/usr/bin:/bin"
export LD_LIBRARY_PATH="$tools/usr/lib/x86_64-linux-gnu:$tools/lib/x86_64-linux-gnu:$tools/usr/lib/x86_64-linux-gnu/pulseaudio"
export SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=dummy
mkdir -p "$project/build/menu-host-user"
export OPENTS_PS4_TEST_DATA=/opt/opents-multiplayer-data
export OPENTS_PS4_TEST_USER="$project/build/menu-host-user"
export OPENTS_PS4_MENU_TEST_FRAMES=1
export OPENTS_PS4_TEST_SELECT_TS=1
export OPENTS_PS4_SNAPSHOT="$project/build/menu-host/main-menu.bmp"
timeout -k 5 180 "$project/build/menu-host/opents-ps4-menu" > "$project/evidence/menu-host-console.txt" 2>&1
cp "$project/build/menu-host-user/menu.log" "$project/evidence/menu-host-run.txt"
grep -q PS4_MENU_FRAME_PRESENTED "$project/evidence/menu-host-run.txt"
grep -q 'PS4_HOST_MENU_CHECK frames=1' "$project/evidence/menu-host-run.txt"
tail -35 "$project/evidence/menu-host-run.txt"
