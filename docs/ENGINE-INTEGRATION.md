> Historical milestone. For current DS4 controls and test coverage, see [DualShock 4 guide](DUALSHOCK4.md) and [controls results](CONTROLS-RESULTS.md).

# PS4 engine menu milestone

Historical 0.2 menu milestone. For the current audio/gameplay build, see [0.3 play test](PLAYTEST.md) and [current results](PLAYTEST-RESULTS.md).

The engine now has a distinct `platform/ps4` build. `OPENTS_PS4` selects PS4 startup and presentation, while `OPENTS_PORTMASTER` reuses the existing portable frontend and Win32 compatibility branches. CMake targets **Generic / x86-64 / FreeBSD ELF**, not Linux. The original 0.1 diagnostic build remains a separate target and package.

## Changes

- `_GNU_SOURCE` exposes the SDK's POSIX time, locale and file declarations. An early C `stdlib.h` include supplies `abs` before the SDK's older libc++ `cmath` header.
- `OpenTSSourceLocation` retains file/line save diagnostics using Clang builtins when `<source_location>` is unavailable. It does not change serialized fields.
- Vector storage checks use available range checks or pointer-iterator checks. The data structures and storage layout remain unchanged.
- INI lookups construct string keys where the older SDK libc++ lacks heterogeneous unordered-map lookup.
- PS4 startup searches game-data directories, chooses a separate writable user directory, loads deployment/search settings, creates the existing engine surfaces, registers classes and enters the real `Main_Game` function.
- The PS4 renderer uses the SDK sample's window-surface/software-renderer path. It uploads the engine's RGB565 frames, composes the cursor and explicitly updates the window surface.
- Menu-entry and successful menu-frame log markers distinguish initialization from presentation. The host-only test mode can capture a frame and request exit after a chosen number of menu frames.
- This milestone supplies no audio output device and no network transport. Network buttons are disabled, including the original menu artwork. The boot test and the menu test remain separate applications.

## Build

Use the same OpenOrbis v0.5.4 / LLVM 18 SDK setup as the boot test:

```sh
bash scripts/setup-sdk.sh
bash scripts/build-menu.sh
```

Ubuntu 24.04 / WSL2 needs Clang 18, LLD 18, CMake, make, Python 3, curl and binutils. The setup script extracts the packager's OpenSSL compatibility library locally. The menu build pins compiler paths in its toolchain file and limits tool discovery to Linux paths to avoid slow WSL searches through Windows applications.

The source target is `build/menu-ps4/opents-ps4-menu.elf`. The package output is `build/menu-package/IV0000-OTPS40002_00-OPENTSPS4MENU001.pkg`. The `OTPS40002` development identifier and version `00.20` keep it separate from the original `OTPS40001` boot test.

## Console setup and observations

Use your existing homebrew package installer and current firmware. Install the **Menu Test** package. The console's firmware and homebrew versions remain unknown, so installation and native execution require a real console test.

Copy your complete, legally obtained Tiberian Sun game-data folder to one of:

```text
/data/opents-ps4/data/
/mnt/usb0/opents-ps4/data/
/mnt/usb1/opents-ps4/data/
/app0/data/   (reserved for separately packaged data; none is included)
```

The initial probe checks `tibsun.mix` and `local.mix`; **those two files alone are not a full installation**. Menu artwork, fonts, INIs and other archives are loaded by the engine. Missing initial candidates open the diagnostic screen. Malformed or incomplete data may still fail during engine initialization.

Settings and logs use `/data/opents-ps4/user/`. Collect `menu.log` and any engine log in that directory. Useful markers are `PS4_ENGINE_START`, `PS4_SURFACES_READY`, `PS4_ENGINE_MAIN_GAME`, `PS4_MENU_ENTERED` and `PS4_MENU_FRAME_PRESENTED`. A marker in a host log is not proof of console execution.

Use the existing controller cursor controls: left stick moves the cursor, Cross selects and Circle cancels when SDL supplies the expected mapping. Actual DS4 mapping, reconnection and TV output must be checked on the console. USB keyboard/mouse availability is unverified. Use Close Application if input does not respond.

Campaigns, skirmish, save/load, audio, touchpad and networking are outside the validated scope of this menu milestone even where inherited menu buttons or engine code exist.
