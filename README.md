# Current build: Startup & PS4 Labels Test 0.5.8

Moves historical diagnostic exports out of launch, brings the loading message forward and updates PS4 About/support labels while keeping donation links unchanged. Install `OpenTS-PS4-0.5.8-startup-test.pkg`; keep existing game data, movies, saves and Android unchanged. See [changes and installation](docs/STARTUP-058-RELEASE-NOTES.md). Physical startup timing remains to be confirmed.

# Earlier build: Cutscene & Launch Test 0.5.7

Fixes reproduced cutscene corruption at the PS4's 853-pixel surface width, removes per-write synchronous USB logging during startup, and adds a loading message with timed diagnostics. Install `OpenTS-PS4-0.5.7-media-test.pkg`; keep Android 1.4.4 and existing game files unchanged. See [installation and validation](docs/MEDIA-057-RELEASE-NOTES.md). Physical PS4 testing is still required.

# Earlier build: Cutscene & Menu Timing Test 0.5.6

Introduced the PS4-native wall-clock correction, bounded movie colour table and cached desync-report recovery. Its sampled movie tests used 640-pixel surfaces and did not cover the PS4's odd-width decoding defect fixed in 0.5.7. [Earlier notes](docs/MEDIA-056-RELEASE-NOTES.md).

# Earlier build: Android 1.4.4 Crossplay Test 0.5.5

Fixes the reproduced first-mission infantry walking discrepancy on PS4 while keeping Android 1.4.4 unchanged. The corrected hosted PS4 engine and unchanged Android APK completed frame 3600 with all 128 shared samples matching through frame 3584. The native PS4 package builds and extracts correctly; physical PS4 acceptance is still required. Install `OpenTS-PS4-0.5.5-crossplay-test.pkg` and retry Co-Commanders GDI Mission 1. Existing game data stays at `/data/opents-ps4/data` or `USB:/opents-ps4/data`; movies remain optional. [Evidence, installation and limits](docs/DESYNC-055-RELEASE-NOTES.md).

# Earlier build: Desync Report Recovery 0.5.4

Repairs the console-confirmed unsupported filesystem operation that prevented detailed desync reports reaching USB. At startup, recovers up to three existing internal reports to USB and embeds their contents in the main log. Install `OpenTS-PS4-0.5.4-recovery-test.pkg`, keep USB inserted, open to the menu, then close and collect the logs; no new match is needed just to retrieve the existing frame-905 report. The Android/PS4 desync remains under investigation. Android is unchanged. [Evidence, recovery steps and limits](docs/DESYNC-054-RELEASE-NOTES.md).

# Earlier build: Android-reference Sync Test 0.5.3

PS4-only compatibility changes align simulation math and the protocol-13 free-unit rule with the unchanged normal Android reference. Adds bounded desync histories and automatic USB reports, radar notification alignment, explanatory download errors, and the requested **OpenTS-PS4 (C&C TS & FS)** name/cover icon. Install `OpenTS-PS4-0.5.3-sync-test.pkg`. The reported physical crossplay desync is not yet confirmed resolved. [Findings, installation and next test](docs/DESYNC-053-RELEASE-NOTES.md). No Android source, APK or release was changed.

# Earlier build: Android Coverage Test 0.5.2

Adds optional native keyboard/mouse, touchpad pan/pinch, USB save backups and room/report exports, setup reopening, public IPv4 details and private USB update guidance. Install `OpenTS-PS4-0.5.2-features-test.pkg`. Existing data/saves are reused. Default multiplayer now matches the actual normal Android 1.4.3 package (protocol 13); the older public preview remains selectable (12). [Feature coverage, instructions and physical-test limits](docs/PARITY-052-RELEASE-NOTES.md). Android APK updating is adapted to manual private PS4 PKG installation; full console acceptance remains incomplete.

# Earlier build: Public Multiplayer Test 0.5.1

Adds Internet rooms, public profiles and an authenticated TLS relay, plus Android 1.4.3 compatibility mode. Install `OpenTS-PS4-0.5.1-public-test.pkg` and launch **OpenTS Online Test 0.5.1**. Existing data and saves are reused. [Connection steps and limitations](docs/NETWORK-051-RELEASE-NOTES.md). Physical PS4-to-Android crossplay remains to be tested; full Android parity is not claimed.

# Earlier build: LAN Test 0.5.0

Adds native nonblocking UDP, enables LAN menus and connects the inherited multiplayer/Co-Commanders paths. Install `OpenTS-PS4-0.5.0-lan-test.pkg` and launch **OpenTS LAN Test 0.5.0**. Existing game files, saves and the fast scaler are retained. [LAN instructions and compatibility limits](docs/NETWORK-050-RELEASE-NOTES.md). This protocol-13 build is not claimed compatible with the public protocol-12 Android APK; Internet relay/profile features remain disabled. Console networking acceptance is pending.

# Earlier build: Fast Scale Test 0.4.13

[Android feature coverage and remaining gaps](docs/ANDROID-PARITY.md): full parity is not yet complete; LAN/public multiplayer are disabled by platform stubs.

Targets the roughly 26 ms/frame composition bottleneck measured on PS4 in 0.4.12. A cached nearest-neighbour scaler replaces SDK scaled blits for the main image and zoom, and only borders are cleared. Install `OpenTS-PS4-0.4.13-fast-scale-test.pkg` and launch **OpenTS Fast Scale Test 0.4.13**. Existing data/saves are reused. [Release notes](docs/VIDEO-0413-RELEASE-NOTES.md). Console performance acceptance remains pending.

# Earlier build: Frame Rate Test 0.4.12

Converts pixels before scaling and removes the extra post-VSYNC pacing delay. Install `OpenTS-PS4-0.4.12-frame-rate-test.pkg` and launch **OpenTS Frame Rate Test 0.4.12**. Existing data/saves are reused. USB logs now include five-second presentation timings for menu and mission comparisons. [Release notes](docs/VIDEO-0412-RELEASE-NOTES.md). PS4 performance acceptance remains pending.

# Earlier build: Surface Size Test 0.4.11

Removes the remaining engine renderer-size queries that asserted on PS4 after the surface backend opened. Install `OpenTS-PS4-0.4.11-surface-size-test.pkg` and launch **OpenTS Surface Size Test 0.4.11**. Existing installed data is reused; no download or movies are needed. [Release notes](docs/VIDEO-0411-RELEASE-NOTES.md). Console acceptance remains pending.

# Earlier build: Surface Menu Test 0.4.10

Fixes the SDL viewport assertion after Start game with surface blits and corrected engine readiness checks. Install `OpenTS-PS4-0.4.10-surface-menu-test.pkg` and launch **OpenTS Surface Menu Test 0.4.10**. Existing data is reused; movies and another download are unnecessary. [Release notes](docs/VIDEO-0410-RELEASE-NOTES.md). PS4 acceptance remains pending.

# OpenTS-PS4 — Game Files Fix 0.4.9

Fixes the reported setup-text flicker by drawing into a back buffer and flipping at vertical sync, with no redraw of unchanged screens. The user's 0.4.8 log identifies the download failure as `0x8095F00C` (unknown certificate authority). This build embeds and loads current Mozilla trusted roots, retains them for the native HTTP context, enables certificate/hostname/date verification, and uses keepalive connections. Exact errors remain visible and are logged to USB.

For English setup choose **Download freeware game files → Game + campaigns + music — 147 MB**. This installs all playable mission data and music to **`/data/opents-ps4/data`**, then offers Start game. The larger 1.24 GB choice also downloads campaign movies. Folder/ZIP import and Spanish/German/French choices remain available. Settings/saves stay at `/data/opents-ps4/user`. [Full game-data, USB and setup guide](docs/GAME-DATA.md).

The new PKG is **`OpenTS-PS4-0.4.9-game-files-fix.pkg`**, a separate title **OTPS40017**, app version **00.49**. Source and work are retained privately; all previous builds are preserved. [Release notes](docs/SETUP-049-RELEASE-NOTES.md).

Local validation includes real English package checksums/extraction/install, installed-file CRC/length checks, the native HTTPS API-contract fixture, and double-buffer ownership checks. These are not a claim of console TLS or physical flicker testing. The user's console has confirmed 0.4.8 reaches setup, detects the DS4 and writes USB logs; the new changes still need console acceptance.

---

# OpenTS-PS4 - Game Files Test 0.4.8

The first-run **Install game files** menu follows Android: choose English/Spanish/German/French, download the freeware packages, import a folder, or import a ZIP. It uses the controller and needs no game assets to draw. Downloads/imports install to **`/data/opents-ps4/data`** internally; complete existing USB data also works from **`USB/opents-ps4/data`**. Settings and saves remain separate. See [game-data and setup instructions](docs/GAME-DATA.md).

The user's **USB Raw Reply Test 0.4.7** photo and actual USB log confirm `/mnt/usb0` write/read-back on PS4 Pro, firmware **11.00**, GoldHEN **2.4b18.9**. The full engine now uses that same raw SDK access method before opening its USB logger. This confirms the standalone USB component only, not the new full engine's startup timing or runtime.

**Game Files Test 0.4.8** uses a separate title ID, `OTPS40016`, preserving every earlier installed test and delivered build. Install `OpenTS-PS4-0.4.8-game-files-test.pkg` with USB connected, launch it, then try English setup or import. [Release notes and verification limits](docs/SETUP-048-RELEASE-NOTES.md). No console firmware changes or public publication are part of this work.

The menu/import/installer-decoding/language paths are tested locally. Native engine, HTTPS downloads, controller handling, graphics/audio, campaign progression and save/load still require console validation. Earlier CE-34878-0 is not declared resolved merely because the PKG builds.

---

# Historical raw GoldHEN reply test 0.4.7

The user's 0.4.6 photo shows **SDK `0xFFFFFFFF`, errno `0x00000100`, ACCESS REQUEST NOT CALLED**, with `/mnt` still inaccessible and internal write/read-back working. `0x100` matches the official SDK version constant. The old POSIX-style wrapper maps a carry-set raw value into errno, so the access request was blocked before being tried. Raw-return handling is the next compatibility issue to verify; USB logging is not yet confirmed.

**USB Raw Reply Test 0.4.7** (`OTPS40015`) preserves raw RAX and carry separately. It accepts only the exact published `0x100` version marker, including the observed carry-style form, then makes the same single current-process GoldHEN access request and measures `/mnt`/USB outcomes. Ordinary errors, zero, other versions and unknown upper bits still block the request. No request return alone is treated as filesystem success.

Install `OpenTS-PS4-0.4.7-usb-raw-reply-test.pkg` with the USB connected, then photograph the persistent screen. No game data needed; close through the PS menu. [Scope, results and checks](docs/RAW-047-RELEASE-NOTES.md).

The existing GoldHEN process-access scope from 0.4.6 is unchanged: no new exploit, firmware/GoldHEN update, persistent settings change, process-memory access or drive formatting. All previous builds and source remain preserved privately.

---

## Historical GoldHEN USB access test 0.4.6

The user's 0.4.5 photo shows `/` and `/data` open successfully, but `/mnt` and all sixteen candidate USB roots return `0x80020002`. Internal write/read-back succeed. The same FAT32 USB installs these packages successfully. This points to the app's filesystem view/access, rather than failure of console-wide USB detection.

**USB Access Test 0.4.6** (`OTPS40014`) checks the existing GoldHEN SDK service and, when `/mnt` is inaccessible and a recognized API version is reported, requests GoldHEN's current-process access setup. It displays `/mnt` before/after, API/request return codes and the USB directory/write table. This is an actual access-request candidate; success on the user's console is not yet established.

Install `OpenTS-PS4-0.4.6-usb-access-test.pkg` with USB connected; no game data is needed. Close through the PS menu. [Scope, instructions and validation](docs/ACCESS-046-RELEASE-NOTES.md).

The call uses the existing installed GoldHEN session and changes the calling process's runtime credentials/filesystem view if granted. It does not install another exploit, patch firmware, update GoldHEN, change persistent console settings, read/write other processes, mount drives or reformat storage. Original builds and source are retained privately.

---

## Historical USB mount check 0.4.5

**Confirmed by the user's photograph:** USB Results Screen 0.4.4 displayed on PS4 Pro / 11.00 / GoldHEN 2.4b18.9. Internal write, read-back and fsync succeeded. All four USB0/USB1 file opens returned `0x80020002`. The user confirms a FAT32 USB was connected throughout and that the PKG was installed from this same USB. The console can read the drive; access from the app remains unresolved. No full-engine, SDL, pad or audio success is claimed.

**USB Mount Check 0.4.5** (`OTPS40013`) tests existing `/mnt/usb0` through `/mnt/usb7` and candidate `/usb0` through `/usb7` paths, with separate directory-open and test-log results on a persistent screen. It does not mount drives, change access permissions, execute a jailbreak payload or modify firmware/settings. New package: `OpenTS-PS4-0.4.5-usb-mount-check.pkg`.

[Instructions and result meanings](docs/MOUNT-045-RELEASE-NOTES.md) | [game data folder tree](docs/GAME-DATA.md)

---

## Historical persistent USB results screen 0.4.4

**USB Results Screen 0.4.4** keeps the selected log destination, write/read-back results and all USB open error codes visible on the television until the app is closed using the PS menu. No game data, pad or audio initialization is required. Install `OpenTS-PS4-0.4.4-usb-results-screen.pkg`, title `OTPS40012`.

The user reported that 0.4.3 appeared to select internal storage, but its notification disappeared before the USB codes could be read. This build adds a persistent display using direct PS4 VideoOut. The new display has been locally rendered and the native package built/inspected, but has not yet been physically verified.

[Instructions and host-rendered example](docs/SCREEN-044-RELEASE-NOTES.md) | [game data locations](docs/GAME-DATA.md)

---

## Historical USB path diagnostic 0.4.3

**New console evidence:** Launch Probe 0.4.2 displayed “main reached, log opened” on the user's PS4 Pro (11.00, GoldHEN 2.4b18.9). This confirms that probe reached main. No USB report was found; 0.4.2 did not identify its selected destination or verify writes, so internal fallback remains a possibility. The full engine and SDL startup are still unverified.

Try **OpenTS-PS4-0.4.3-usb-path-probe.pkg**, title `OTPS40011`. It identifies the exact USB/internal path, reports open error codes, and checks write/read-back. Insert USB before launch; no game data is needed. A black surface is expected. Close using the PS menu.

[0.4.3 test instructions and possible log locations](docs/PATH-043-RELEASE-NOTES.md) | [game data folder tree](docs/GAME-DATA.md)

---

## Historical launch-isolation candidates 0.4.2

**Console reports:** Controls Test 0.4 and both 0.4.1 diagnostics failed to open with CE-34878-0; the two 0.4.1 builds produced no USB logs. Target now confirmed: **PS4 Pro, firmware 11.00, GoldHEN 2.4b18.9**. No successful console launch is claimed.

The native link step had produced an extra interpreter header, resulting in two `PT_INTERP` entries after OpenOrbis conversion. The 0.4.2 candidates suppress the compiler-added interpreter and validate the converted layout. This is a confirmed artifact correction, **not a confirmed diagnosis or hardware fix**.

Try **OpenTS-PS4-0.4.2-launch-probe.pkg** (`OTPS40008`) first. It uses direct kernel calls to request an entry notification before the C runtime, then another notification from main. It needs no game data, SDL, controller or audio initialization. Leave USB connected before launch; it tries `opents-ps4/logs/launch-probe.log`, then internal storage. Close it from the PS menu; a black application surface is expected.

[0.4.2 installation, test order and interpretation](docs/LAUNCH-042-RELEASE-NOTES.md) | [game data folder tree](docs/GAME-DATA.md)

The corrected Startup Check (`OTPS40009`) and Engine Retry (`OTPS40010`) are separate candidate installations. Only proceed to them after the simpler probe succeeds. Full engine data belongs at **`USB/opents-ps4/data/`** or **`/data/opents-ps4/data/`**; saves/settings remain at `/data/opents-ps4/user`. Earlier packages and the external PortMaster source are preserved. Source and packages remain private and unpublished.

---

## Historical 0.4.1 diagnostic implementation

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
