# OpenTS-PS4 — 0.1 boot test

Private experimental PS4 homebrew development, started 8 December 2026. Primary intended test device: a homebrew-enabled PS4 Pro; firmware and GoldHEN version are unknown.

**A native x86-64 ELF, OELF, eboot and homebrew PKG have been built. This is a diagnostic application, not playable Tiberian Sun. No physical PS4 testing has occurred.**

The boot test shows SDL2 software graphics, SDL-reported output dimensions, aspect-preserving scaling, joystick connection and raw input activity, game-data candidate detection and diagnostic logging. It recognizes the two common Sony DS4 USB VID/PID pairs when SDL exposes them, and records the name and GUID otherwise. PS4 SDL may expose synthetic IDs; actual DS4 identification and hotplug behavior need console testing.

| Check | Result |
|---|---|
| PS4 compile/link, LLVM 18 + OpenOrbis v0.5.4 | Passed |
| OELF / eboot conversion and PKG generation | Passed |
| Extracted PKG executable matches built eboot | Passed |
| Linux SDL dummy-video boot, 5 frames | Passed |
| Synthetic SDL controller button and axis, 5 frames | Passed; this is not a DS4 hardware test |
| Scaling, missing/empty/mixed-case/non-file data tests | Passed |
| Full engine, audio, campaigns, skirmish | Not built for PS4; dependency blockers documented |
| Installation, controller, TV output, filesystem on PS4 | Untested |

See [installation and console test steps](docs/INSTALL-TEST.md), [build instructions](docs/BUILD.md), [dependency audit and blockers](docs/AUDIT.md), and [source provenance](docs/PROVENANCE.md). Evidence is under `evidence/`; its image is a Linux dummy-video capture, not a PS4 screenshot.

The existing PortMaster source is preserved verbatim under `engine/` for the next stage. The root build deliberately builds `src/` only. Existing Android, ARM64 and RISC-V build directories and repositories were not modified.

No original game data is included. File detection checks only for nonempty regular files named `tibsun.mix` and `local.mix`, ignoring case. It does not verify archive contents, ownership, completeness, or playability. Gameplay, save integration, touchpad cursor control, audio and networking remain future work.

New code uses GPL-3.0-or-later; see [LICENSE.md](LICENSE.md). Existing dependency licenses remain in the engine snapshot. SDL2 and OpenOrbis tool/runtime notices are documented in [third-party notices](docs/THIRD-PARTY.md).
