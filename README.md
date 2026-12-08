# OpenTS-PS4 — 0.2 engine menu test

Private experimental PS4 homebrew port. The **full engine now compiles and links for PS4**, and a homebrew PKG has been generated and extraction-verified. **No physical PS4 testing has occurred.** Firmware/homebrew compatibility with the user's PS4 Pro remains unknown.

The same PS4 startup and software-rendering code was also built for Linux validation. With the user's existing game data it completed engine initialization, rendered the Tiberian Sun / Firestorm selection screen, accepted a synthetic mouse selection, rendered the Tiberian Sun main menu, and exited cleanly. The screenshots are **Linux captures**, not console screenshots.

![Local Tiberian Sun menu validation](evidence/menu-host-main-menu.png)

| Check | Result |
|---|---|
| Full engine compile/link against OpenOrbis v0.5.4 / LLVM 18 | Passed |
| ELF/OELF/eboot conversion and menu PKG | Passed |
| PKG extraction, eboot and runtime module byte comparisons | Passed |
| Linux run using the PS4 startup/presentation path | Passed |
| Game selection → Tiberian Sun menu → normal exit | Passed with synthetic mouse input |
| Missing-data diagnostic and normal exit | Passed locally |
| PS4 installation, TV output and DualShock 4 input | Untested |

[Build and console test instructions](docs/ENGINE-INTEGRATION.md) · [verification details](docs/MENU-TEST-RESULTS.md) · [source provenance](docs/PROVENANCE.md)

Use `bash scripts/build-menu.sh` for the new engine target. Its package is `build/menu-package/IV0000-OTPS40002_00-OPENTSPS4MENU001.pkg`, development title ID `OTPS40002`, app version `00.20`. Logs and settings go to `/data/opents-ps4/user/`; collect `menu.log` after testing.

Copy the **complete** legally obtained game-data folder to `/data/opents-ps4/data` or `opents-ps4/data` on a console-readable USB drive. No game data is included. The startup file probe is only a hint; the real engine loads and parses the archives and resources.

Audio and networking are disabled for this milestone. Original artwork may still show network labels, but those choices are disabled. Campaigns, skirmish, save/load, touchpad and actual DS4 mapping have not been validated on PS4. This is a menu milestone, not a verified playable console port.

The original 0.1 diagnostic target and artifacts remain intact; see [boot-test build instructions](docs/BUILD.md) and [boot-test installation steps](docs/INSTALL-TEST.md). Existing Android, ARM64 and RISC-V repositories and builds were not modified. The initial PortMaster snapshot is preserved in the first commit; current `engine/` files contain targeted PS4 compatibility edits.

New code uses GPL-3.0-or-later; see [LICENSE.md](LICENSE.md) and [third-party notices](docs/THIRD-PARTY.md).
