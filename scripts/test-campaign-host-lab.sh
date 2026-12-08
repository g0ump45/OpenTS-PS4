#!/usr/bin/env bash
set -euo pipefail
ulimit -c 0
mode=campaign
case "$mode" in campaign|skirmish) ;; *) exit 2;; esac
work="$(cd -- "$(dirname -- "$0")" && pwd)"
project="$(cd "$work/.." && pwd)"
tools=/opt/opents-tools
export LD_LIBRARY_PATH="$tools/usr/lib/x86_64-linux-gnu:$tools/lib/x86_64-linux-gnu:$tools/usr/lib/x86_64-linux-gnu/pulseaudio"
export SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=dummy
export OPENTS_PS4_TEST_DATA=/opt/opents-multiplayer-data
export OPENTS_PS4_TEST_USER="$project/build/campaign-mission-user"
mkdir -p "$OPENTS_PS4_TEST_USER"
printf 'safe\n' > "$OPENTS_PS4_TEST_USER/display.cfg"
export OPENTS_PS4_CAMPAIGN_TEST=1 OPENTS_PS4_CAMPAIGN_FAST=1
export OPENTS_PS4_MENU_TEST_FRAMES=1 OPENTS_PS4_AUTOPLAY="$mode"
unset OPENTS_PS4_TEST_SELECT_TS OPENTS_PS4_SNAPSHOT
export OPENTS_PS4_GAME_TEST_FRAMES=360
export OPENTS_PS4_GAME_SNAPSHOT="$project/build/campaign-mission-user/game.bmp"
export OPENTS_PS4_AUDIO_CAPTURE="$project/build/campaign-mission-user/audio.wav"
export OPENTS_PS4_AUDIO_CAPTURE_GAMEPLAY=1 OPENTS_PS4_AUDIO_CAPTURE_SECONDS=12
set +e
timeout -k 5 600 "$project/build/menu-host/opents-ps4-menu" > "$project/evidence/campaign-mission-console.txt" 2>&1
result=$?
set -e
cp "$OPENTS_PS4_TEST_USER/menu.log" "$project/evidence/campaign-mission-run.txt"
printf '%s\n' "$result" > "$project/evidence/campaign-mission-exit.txt"
tail -40 "$project/evidence/campaign-mission-run.txt"
test "$result" -eq 0
grep -q PS4_HOST_GAME_CHECK "$project/evidence/campaign-mission-run.txt"
grep -q PS4_AUDIO_GAMEPLAY "$project/evidence/campaign-mission-run.txt"

grep -q "base production save/load sequence complete" "$project/evidence/campaign-mission-run.txt"
