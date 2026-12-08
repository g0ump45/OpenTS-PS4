> Historical milestone. For current DS4 controls and test coverage, see [DualShock 4 guide](DUALSHOCK4.md) and [controls results](CONTROLS-RESULTS.md).

# OpenTS-PS4 0.3 — audio and gameplay play test

This build adds the engine's SDL audio output adapter and addresses an object-lifecycle failure found while quitting a campaign. The full engine and homebrew package build for PS4. Campaign and skirmish startup have passed **local Linux validation using the PS4 frontend code**. No physical PS4 execution or audio output has been tested.

## Build

Use Ubuntu 24.04 / WSL2 with the existing OpenOrbis v0.5.4 / LLVM 18 setup:

```sh
bash scripts/setup-sdk.sh
bash scripts/build-playtest.sh
```

Dependencies remain Clang/LLD 18, CMake, make, binutils, Python 3 and the SDK. SDL2 provides the audio device; miniaudio remains available for decoding/resampling with its own device I/O disabled. The existing `build-menu.sh` entry point now forwards to the current play-test builder. Older release source archives retain their original builders.

The internal target name remains `opents-ps4-menu`; the current product package is:

```text
build/playtest-package/IV0000-OTPS40003_00-OPENTSPS4PLAY001.pkg
```

It uses development title ID `OTPS40003`, app version `00.30`, separate from the preserved 0.1 and 0.2 applications. This port milestone version is separate from the inherited engine's base version.

## First console test

1. Keep your current firmware and enabled homebrew environment. Install the **OpenTS-PS4 Play Test** PKG using your existing package installer.
2. Supply the **complete**, legally obtained game-data folder at `/data/opents-ps4/data`, `/mnt/usb0/opents-ps4/data` or `/mnt/usb1/opents-ps4/data`. No game archives are supplied. The initial `tibsun.mix`/`local.mix` probe alone does not establish a complete installation.
3. For a first test matching the validated logical resolution, put a single line `safe` in `/data/opents-ps4/user/display.cfg`. Display options remain available; other layouts have not been tested in this gameplay milestone.
4. Launch the application. Use TV/HDMI audio for the initial sound check. Controller-headset routing is unverified. Listen for the startup movie/menu music, then choose **Tiberian Sun → New Campaign → a campaign → difficulty**, or **Skirmish → configure → Start Game**.
5. Check that the battlefield renders, simulation progresses, input responds and music/voices/effects are audible. Try quitting through the normal menu. This is an experimental play test, not a completed compatibility certification.
6. Collect `/data/opents-ps4/user/menu.log`, plus any engine log written in that directory. Return the firmware and GoldHEN/homebrew versions, selected scenario, audio route, and any visible error or freeze.

The application attempts audio without making audio-device failure fatal to gameplay. Useful log markers include:

```text
PS4_AUDIO_SYSTEM
PS4_AUDIO_OPEN
PS4_AUDIO_ENGINE_INIT
PS4_GAMEPLAY_START
PS4_GAMEPLAY_TICK
PS4_AUDIO_SUMMARY
PS4_AUDIO_GAMEPLAY
```

On console, the expected SDL audio driver is `ps4`; local validation logs report `dummy`. Successful callback/sample counters do not prove sound reached a television. An unavailable output device logs an initialization/open failure and leaves the engine able to continue silently.

## Audio adapter

The adapter presents the existing engine device interface with float stereo, 48,000 Hz and 1,024-frame callback periods. It feeds the engine's real mixer into SDL and leaves the existing stream feeder and decoders intact. The application holds an audio-subsystem reference until shutdown so device recovery does not repeatedly reinitialize the SDK's audio backend. Pause, stop and close synchronize with SDL before callback-owned resources are released.

The callback performs no file I/O or buffer allocation. It silences non-finite samples, clamps out-of-range output, and records counters. Host-only instrumentation can capture bounded post-mixer PCM and reset capture at gameplay start; WAV writing happens after the device closes. Autoplay, capture and forced test exits are compiled only into the Linux validation build. The native application has no 360-frame test limit.

Upstream references: [SDL PS4 audio backend](https://github.com/OpenOrbis/SDL-PS4/blob/master/src/audio/ps4/SDL_ps4audio.c), [backend buffer definition](https://github.com/OpenOrbis/SDL-PS4/blob/master/src/audio/ps4/SDL_ps4audio.h). The backend supports float stereo at 48 kHz and uses two output buffers; actual native routing/latency still needs console verification.

## Current limits

Networking remains disabled. Physical DS4 behavior, HDMI output, native audio, long sessions, mission completion, campaign progression and save/load compatibility remain unverified. The current checks establish short local campaign/skirmish startup and simulation, not a complete game playthrough. See [test results](PLAYTEST-RESULTS.md).
