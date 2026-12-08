# OpenTS-PS4 - USB logging diagnostic 0.4.1

**Hardware report:** the user's first console test, Controls Test 0.4, failed with CE-34878-0. No console log or firmware version is available yet. The cause is undiagnosed. New builds below are not physically verified and are not a confirmed crash fix.

**Put game data at `USB/opents-ps4/data/`**, with `tibsun.mix`, `local.mix` and the remaining complete game data directly inside that folder. Internal alternative: `/data/opents-ps4/data`. See [game data, saves and USB logs](docs/GAME-DATA.md) for the folder tree.

USB logging diagnostic builds append immediately to **`USB/opents-ps4/logs/opents-ps4.log`**. Insert a writable USB drive before launch. USB0 is preferred, then USB1; internal fallback is `/data/opents-ps4/user/menu.log`. Prior internal logs are copied to USB when available. Saves/settings remain internal at `/data/opents-ps4/user`.

- **Startup Check**, title `OTPS40007`: separate app without engine/game data; staged video, direct pad and quiet audio-tone checks. Try this first for the launch failure. Cross toggles tone after initialization; Options exits.
- **USB Logs Test**, title `OTPS40006`: full engine with early USB logging and startup markers. Separate installation from Controls Test 0.4.

[Installation and diagnostic release notes](docs/USB-LOGS-RELEASE-NOTES.md). Both packages are private, unpublished test builds. No firmware changes are needed or requested. The ongoing base production/save/load fixture is experimental; campaign completion is not certified.

---

## Historical 0.4 local validation

Native PS4 executable and homebrew PKG built with direct OpenOrbis pad input. Local Linux tests using the PS4 frontend navigated the real menus and exercised campaign/skirmish selection, move orders, drag selection, camera control, groups, pause/resume and input recovery.

**No physical PS4 controller, installation, gameplay or audio testing is claimed.** This is ready for a console test, not a completed campaign compatibility certification.

![Local Linux campaign capture after controller/camera checks](evidence/controls-campaign.png)

| Check | Result |
| --- | --- |
| Local campaign, GDI1A.MAP | Controller sequence passed, frame 1495, exit 0 |
| Local skirmish, G_CANYON.MAP | Controller sequence passed, frame 14382, exit 0 |
| Select / move / drag | Real unit selected; move mission queued; position changed; drag selected from empty selection |
| Camera / modal menus | Right-stick pan, neutral stability, Touchpad groups, Circle close and Options pause/resume passed |
| Recovery | Held click released on disconnect/focus loss; held input blocked until neutral on return |
| Geometry | Fixed imported rectangle properties and a 16-pixel campaign targeting mismatch; both full targets rebuilt |
| Native output | ELF, OELF, eboot and separate PS4 PKG built and extraction-verified |
| Physical PS4 | Untested |

[Controls and installation](docs/DUALSHOCK4.md) | [exact validation results](docs/CONTROLS-RESULTS.md) | [source provenance](docs/PROVENANCE.md)

Use left stick for the cursor, Cross to select/order, hold Cross and drag to box-select, Circle to cancel, right stick for camera and Options for pause. L2 provides precision, R2 additive selection, L3 ready-building placement, R3 deployment and L2+R3 stop. Touchpad click opens groups/base. The guide includes all defaults and an on-screen DS4 reference is available in Controls. PS4 mappings use a separate `DS4-CONTROLS.cfg`.

Build with `bash scripts/build-controls.sh` after SDK setup. The output is `build/controls-package/IV0000-OTPS40004_00-OPENTSPS4CTRL001.pkg`, title ID `OTPS40004`, app version `00.40`. The inherited engine base version is separate from the port milestone. Host replay and automatic test exits are excluded from native builds.

Supply complete, legally obtained game data under `/data/opents-ps4/data` or `opents-ps4/data` on USB0/USB1. Logs/settings use `/data/opents-ps4/user/`; collect `menu.log`. Start with the guide's safe 640x480 logical layout. Keep the existing homebrew-enabled firmware.

SDL stereo audio remains enabled; both local controller runs produced nonzero 48 kHz PCM with no invalid mixer samples. Networking remains disabled. Deployment, building placement, attack commands, every modifier/zoom combination, save/load, long playthroughs and mission completion still need fuller gameplay and hardware coverage.

All 43 prior distribution files (including 0.1, 0.2 and 0.3) and all 1,423 original external PortMaster source files are preserved. No game archives, firmware or credentials are included. The source/work/package delivery remains an unpublished draft in the private repository.

[License](LICENSE.md) | [third-party notices](docs/THIRD-PARTY.md) | [historical 0.3 results](docs/PLAYTEST-RESULTS.md)
