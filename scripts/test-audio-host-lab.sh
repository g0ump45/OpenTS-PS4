#!/usr/bin/env bash
set -euo pipefail
work="$(cd -- "$(dirname -- "$0")" && pwd)"
project="$work/.."
tools=/opt/opents-tools
export PATH="$tools/usr/bin:/usr/bin:/bin"
export LD_LIBRARY_PATH="$tools/usr/lib/x86_64-linux-gnu:$tools/lib/x86_64-linux-gnu:$tools/usr/lib/x86_64-linux-gnu/pulseaudio"
mkdir -p "$project/build/audio-test"
"$tools/usr/lib/llvm-18/bin/clang++" -std=c++20 --sysroot="$tools" --gcc-toolchain="$tools/usr" -stdlib=libc++ -isystem "$tools/usr/include/x86_64-linux-gnu" -I"$tools/usr/include" -I"$tools/usr/include/SDL2" -I"$project/engine/code" -DOPENTS_PS4_HOST_TEST \
 "$project/tests/audio_sdl_test.cpp" "$project/platform/ps4/audio_sdl.cpp" -L"$tools/usr/lib/x86_64-linux-gnu" -Wl,--allow-shlib-undefined -lSDL2 -pthread -lm -o "$project/build/audio-test/audio-test" > "$project/evidence/play-audio-unit-build.txt" 2>&1
SDL_AUDIODRIVER=dummy OPENTS_PS4_AUDIO_CAPTURE="$project/build/audio-test/adapter.wav" OPENTS_PS4_AUDIO_CAPTURE_SECONDS=1 "$project/build/audio-test/audio-test" > "$project/evidence/play-audio-unit-run.txt" 2>&1
SDL_AUDIODRIVER=opents-missing-driver "$project/build/audio-test/audio-test" --expect-open-failure >> "$project/evidence/play-audio-unit-run.txt" 2>&1
python3 - "$project/build/audio-test/adapter.wav" >> "$project/evidence/play-audio-unit-run.txt" <<'PY'
import wave,struct,sys
with wave.open(sys.argv[1],'rb') as f:
 assert (f.getnchannels(),f.getsampwidth(),f.getframerate())==(2,2,48000)
 assert f.getnframes()>1024
 assert struct.unpack('<hhhh',f.readframes(2))==(0,0,32767,-32767)
print('PASS captured PCM: NaN/Inf silenced, oversized samples clamped, stereo 48 kHz')
PY
cat "$project/evidence/play-audio-unit-run.txt"
