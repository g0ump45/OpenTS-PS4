> Historical milestone. For current DS4 controls and test coverage, see [DualShock 4 guide](DUALSHOCK4.md) and [controls results](CONTROLS-RESULTS.md).

# Audio and gameplay verification — 8 December 2026

## Local results

Both tests used the real engine, PS4 startup/software-presentation path and the new SDL audio adapter under WSL Linux with SDL dummy video/audio. They used the existing local game-data directory; original game archives are not part of the release. Synthetic mouse events navigated the actual menu, campaign/difficulty dialogs and skirmish configuration.

| Run | Scenario reported | Simulation reached | Exit | Captured gameplay PCM |
|---|---|---:|---:|---:|
| Campaign | GDI1A.MAP | Frame 360 | 0 | 12.0 seconds |
| Skirmish | G_CANYON.MAP | Frame 396 | 0 | 2.411 seconds |

The tests require ticks at frames 100, 200 and 300, a battlefield presentation after the requested limit, and normal process exit. The skirmish render landed after frame 360 because rendering and simulation have separate pacing. Frame counts are not PS4 performance measurements. Screenshots were visually inspected and show real battlefield terrain, units and HUD.

`evidence/play-validation.json` records the measured results. Campaign PCM peak/RMS were approximately 0.761/0.066; skirmish PCM peak/RMS were approximately 0.520/0.026. Both were stereo 48 kHz, with nonzero gameplay samples and zero invalid mixer samples reported. WAV captures contain actual post-mixer game output, not the synthetic adapter-test tone. Local dummy-driver callbacks and PCM captures do not prove physical PS4 sound output.

The adapter tests passed invalid-configuration rejection, active callbacks, pause/resume, stop, close/reopen and unavailable-driver failure. Captured synthetic test samples verified that NaN/Inf become silence and oversized samples are clamped correctly. See `play-audio-unit-run.txt`.

## Failure found and fixed

The first campaign run reached gameplay but asserted while quitting: `DisplayClass::Remove` was given an inactive object. Derived destructors can deactivate objects before the base destructor, while `Limbo()` skips its normal removal when the game is stopping. The base destructor's existing fallback then called an API that requires a still-active object.

The fix removes any remaining renderer-layer pointer references directly in the base destructor and resets the recorded layer. Normal `DisplayClass::Remove` assertions remain enabled. Both campaign and skirmish startup/quit were rerun successfully after the fix. The initial failure log is retained as `play-campaign-initial-failure.txt`.

The gameplay test hook was also corrected so queuing a quit cannot mark a second gameplay start and reset the audio capture baseline. The engine briefly passes through menu setup while unwinding; the autoplay harness intentionally does not drive further choices after its gameplay check.

## Native outputs

The final engine compiled and linked against OpenOrbis v0.5.4 / LLVM 18 as a native PS4 x86-64 executable. The SDK generated OELF, eboot, metadata and homebrew PKG. The package magic, extracted executable and runtime-module byte comparisons were verified. `play-artifacts.json`, `play-package.txt` and the ELF/SFO inspection files contain exact hashes and evidence.

Native output uses title ID `OTPS40003`, content ID `IV0000-OTPS40003_00-OPENTSPS4PLAY001`, version `00.30`. Existing 0.1/0.2 artifacts remain unchanged. The 39 pre-existing distribution files and the original external PortMaster source are checksum-checked separately.

No console firmware was modified and no physical PS4 testing occurred. Console audio, routing, real controller input, firmware compatibility, long-term stability, complete campaigns, multiplayer and saves remain outside these verified results.
