> Historical milestone. For current DS4 controls and test coverage, see [DualShock 4 guide](DUALSHOCK4.md) and [controls results](CONTROLS-RESULTS.md).

# Engine menu verification — 8 December 2026

Historical 0.2 menu milestone. For the current audio/gameplay build, see [0.3 play test](PLAYTEST.md) and [current results](PLAYTEST-RESULTS.md).

## Native build

The separate PS4 engine target compiled all selected engine, VQALib, LZO, miniaudio and frontend translation units and linked successfully as a native x86-64 ELF using OpenOrbis v0.5.4 and Clang/LLD 18 under WSL2 Ubuntu 24.04. The SDK generated OELF, eboot, SFO, GP4 and PKG outputs. Package identity is `OTPS40002`, content ID `IV0000-OTPS40002_00-OPENTSPS4MENU001`, version `00.20`.

The package magic was checked, the PKG was extracted, and its embedded eboot and three runtime modules were compared byte-for-byte with the staged build files. ELF platform imports and SFO fields were inspected. Final sizes and SHA256 values are in `evidence/menu-artifacts.json`; verification commands/results are in `evidence/menu-package.txt`.

The SDK's C headers use a 16-bit `wchar_t`; miniaudio's C translation unit uses matching wide-literal width. This is a per-source adjustment, not a change to the prebuilt C++ library ABI. Wide/non-ASCII file handling is not independently validated. Existing engine warnings remain; successful compilation is not a claim that every inherited code path is portable.

## Local engine execution

A separate Linux validation executable used the same PS4 startup, software window-surface renderer, offline/audio-disabled configuration and engine sources. It ran under the existing `OpenTS-Display-Build` WSL environment with SDL 2.0.20 and dummy video, using the existing local game-data directory. No game archives were copied into the repository or release.

The checks completed:

1. Real engine initialization, archive/resource discovery, rules, sides, themes and graphical menu loading.
2. Presentation of the Tiberian Sun / Firestorm selection screen, visually inspected in `evidence/menu-host-game-select.png`.
3. Synthetic mouse movement/click selecting Tiberian Sun, followed by its title transition.
4. Presentation of the Tiberian Sun menu with campaign, skirmish and options choices, visually inspected in `evidence/menu-host-main-menu.png`.
5. A queued SDL quit request, return through the engine menu and normal process exit with status 0.

The initial capture check saw a stale loading frame. The final readiness marker was moved after menu restoration and an explicit full presentation. The final screenshots show actual menu choices; evidence does not rely solely on entering a menu function. The static menu also required an explicit quit check so SDL quit could leave its input loop.

The missing-data run exercised the integrated engine application's diagnostic fallback for five frames, with a normal exit. Source-location fallback static assertions passed against the SDK, verifying the call-site line and a nonempty source filename. See `menu-host-run.txt`, `menu-host-missing-data.txt` and `menu-sourceinfo-test.txt`.

The standard first builds and final targeted incremental rebuilds are logged separately. The incremental passes rebuilt changed sources and relinked, avoiding an unusually slow CMake dependency rescan across the Windows-mounted workspace. The final PKG was regenerated from the final native executable and verified again.

## Scope

No physical PS4 installation or execution was tested. No firmware was modified. HDMI output, native SDK renderer behavior, real DS4 mappings/reconnection, audio, networking, campaigns, skirmish, saves and extended gameplay remain unverified. Host SDL is newer than the SDK's SDL 2.0.9, so console execution remains essential.

The 35 pre-existing distribution files, including the 0.1 boot-test artifacts, are checked against `pre-menu-builds-manifest.json` before delivery. The original external PortMaster source remains unchanged; 0.2 edits are confined to this private PS4 repository.
