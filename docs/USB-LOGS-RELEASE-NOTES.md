# Private USB logging diagnostics 0.4.1

The user's first physical attempt with Controls Test 0.4 failed with CE-34878-0. No console log, screen-stage details, firmware or GoldHEN version is available. The cause remains undiagnosed. These packages add evidence collection; neither is a confirmed fix or physically tested here.

## Install and test

1. Insert a writable USB drive before launching. No firmware modification is involved. Use the existing homebrew package installer.
2. Install **OpenTS-PS4-0.4.1-startup-check.pkg**, a separate title `OTPS40007` (version `00.41`). It does not need game data. It displays video-ready, pad initialization and audio initialization in sequence, with delays so the last visible stage can be noted.
3. After initialization, Cross toggles a quiet 440 Hz stereo tone and Options exits. Pad connection and left-stick readings appear on screen. The native backend uses direct OpenOrbis pad calls, not SDL joystick enumeration. No console result is claimed.
4. Read **`USB/opents-ps4/logs/opents-ps4.log`**. Previous internal reports, when available, are appended to `previous-menu.log` and `previous-boot.log` beside it. Originals remain intact. Close the app before removing the USB drive.
5. For the full engine, install **OpenTS-PS4-0.4.1-usb-logs-test.pkg**, separate title `OTPS40006` (version `00.41`). Supply complete game data at **`USB/opents-ps4/data`** or **`/data/opents-ps4/data`**. See the exact [folder tree and data instructions](GAME-DATA.md). Save files and settings remain at `/data/opents-ps4/user`.

## Logging behavior and limits

Both builds prefer writable USB0, then USB1, with internal `menu.log` as fallback. Standard output and error are unbuffered and append to the same descriptor. Open uses `O_SYNC` when supported; stage writes also call `fsync`. This requests immediate writes, but cannot guarantee recovery from storage faults or capture platform crash dumps. Insert-before-launch is required; USB hotplug or mid-run removal is not supported.

An early C initializer is linked before engine global constructors, with no C++ allocation. Native ELF relocation checks verify its position. Startup markers cover main entry, data lookup, game directories, SDL video/audio, surfaces and engine startup. A failure in the platform loader, C runtime or logger itself can still leave no report. There is no signal handler that intercepts or suppresses the system crash screen.

## Local verification

- Logger fixtures: USB0, USB1 and internal fallback, live stdout/stderr/stage visibility before process exit, append preservation and copying prior internal reports passed.
- Standalone host SDL check: video, staged pad fixture, dummy audio-device initialization and clean exit passed. This is not a physical DS4 or speaker test.
- Native engine and standalone ELF/eboot/PKG built with OpenOrbis; extracted executables and runtime modules match the packaged inputs. Both use new title IDs and preserve previous distribution artifacts.

The full engine also contains the ongoing host campaign fixture and a concrete building-placement crash fix (`TStringID::c_str()` passed to `%s`). That local placement crash is separate from the reported console launch failure. Save/load and mission completion remain experimental and are not certified by this diagnostic release. Host automation is excluded from native builds.

The post-fix local campaign run successfully produced and placed a refinery through L3 and Cross, then timed out waiting for the barracks cameo at fixture stage 13. It did not reach infantry production, save/load or victory. That is an outstanding campaign fixture/gameplay blocker, not a successful playthrough.

All source and diagnostics remain in the private repository with an unpublished draft release. No original game archives, scenario maps or save files are distributed.
