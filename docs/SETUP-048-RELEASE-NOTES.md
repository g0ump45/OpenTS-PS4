# OpenTS-PS4 0.4.8 — Private Game Files Test

This build adds the Android-style first-run **Install game files** flow to the PS4 engine. If usable data is missing it displays language selection, freeware downloads, folder import and ZIP import using a game-asset-independent screen. D-pad selects, Cross confirms, Circle returns/cancels. English, Spanish, German and French package manifests are retained from the existing Android-derived installer. The setup screen itself remains English.

Downloads/imports install internally to `/data/opents-ps4/data`; after completion choose Start game. Manual complete USB data is still supported at `USB/opents-ps4/data`. Settings/saves remain `/data/opents-ps4/user`. [Full instructions](GAME-DATA.md), including storage estimates, source-folder layout, partial-download retry, logs and pending-install recovery.

The engine now obtains current-process GoldHEN access before its early logger opens. The exact raw API version `0x100` is accepted with the observed carry flag; request command 2 is issued once only when needed. This is the helper the user physically verified with USB Raw Reply Test 0.4.7 and a real USB log on PS4 Pro / 11.00 / GoldHEN 2.4b18.9. USB root detection requires an existing `opents-ps4` directory or the 0.4.7 probe report before creating nested log folders. It appends stdout/stderr/stages to `opents-ps4/logs/opents-ps4.log`, with a root-level `OpenTS-PS4.log` fallback and internal fallback.

## Installation and next console test

1. Keep a FAT32 USB connected. Its existing `OpenTS-PS4-USB-TEST.log` is sufficient as the logger anchor; keep that file.
2. Install `OpenTS-PS4-0.4.8-game-files-test.pkg`. This is separate title **OTPS40016**, content **IV0000-OTPS40016_00-OPENTSPS4ENGN008**, app version **00.48**. Earlier builds remain preserved.
3. Launch the new Game Files Test. With no complete game data installed, the first-run menu should appear. Photograph any error that stays on screen.
4. For the simplest first test, leave Game language on English and choose Download freeware game files. Confirm the download, keep network/USB connected and leave the app open. Allow about 3 GB internally. Alternatively choose an installed game folder or ZIP from USB.
5. After completion choose Start game. If the app crashes, close it and retrieve `USB/opents-ps4/logs/opents-ps4.log` or `USB/OpenTS-PS4.log`. Do not remove USB while the app is running.

No original game assets are bundled in the PKG, source or work archives. Installer EXEs are decoded as pinned compressed data, never executed. Imported executable/settings/save files are excluded. LANGUAGE.DLL is parsed for bounded string resources; it is never loaded as native code. Existing data is staged before the final installation, and an incomplete commit is gated by a pending marker. Language-managed files are replaced only during a managed language install.

## Verification and limits

- The user's 0.4.7 hardware evidence confirms standalone USB access/write/read-back; the agent has not physically tested this engine build.
- Local tests exercise folder import, nested ZIP import, direct-file priority, path traversal/link/duplicate/ambiguity rejection, incomplete-install gating, cancellation cleanup, settings/save preservation, SHA256 boundary cases and raw-LZMA extraction/CRC checks.
- A host SDL menu test selects a language, browses a folder, imports data and chooses Start game. Android's bounded language-resource reader has synthetic PE/UTF-16 and format-compatibility tests.
- Local Linux engine menu rendering/audio checks use host SDL, not PS4 graphics/audio hardware.
- Native build and executable/PKG layout results are retained under evidence. PKG extraction is compared against the input executable and packaged runtime files.

**Not yet verified on console:** full engine startup after the early access request, first-run controller/display behavior, HTTPS/TLS/certificates/redirects/resume, full real package extraction in every language, localized glyph rendering, audio, campaign/skirmish play and save/load. An SDK/network/storage error is reported rather than bypassing TLS or checksum checks. Slow or unavailable Spanish link pages may require retry or importing an installed translation folder. Storage availability is guidance only until the PS4 storage query is validated; write failures stop setup.

This is a private, unpublished test milestone. No firmware/GoldHEN update, drive formatting, persistent console setting change, process-memory inspection or public release is performed. The current-process access helper can change that app's runtime filesystem/credentials; it does not modify console firmware. Close through the PS menu to end the process.

[Dependency sources and licenses](SETUP-DEPENDENCIES.md).
