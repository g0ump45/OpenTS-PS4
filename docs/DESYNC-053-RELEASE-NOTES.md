# OpenTS-PS4 0.5.3 — Android-reference sync test

Private test build. Android is the reference: no Android source, APK, release or version is modified. The retained normal Android 1.4.3/code 42 and 1.4.4/code 43 APKs contain the same ARM64 engine bytes (SHA256 `a29a774210083bd7c6e052b1fc2e71ebf6adf6bb873dfce354b4691b4943cc24`). Both use protocol 13. The older publicly tagged preview is a different protocol-12 build; use the separate preview compatibility choice for it.

## Findings and changes confined to PS4

- Android's reference simulation calls `sinf`, `cosf` and `atan2f` in hover movement and a projectile-pitch path. PS4 had substituted double-precision `sin`, `cos` and `atan2`. PS4 now explicitly uses the float overloads at those sites. A focused test reproduces a genuine integer-height difference (80 versus 79) in the old calculation and verifies the new path against the reference float calls. This does not establish identical math-library behavior across every CPU or prove the cause of the reported first-mission desync.
- The threshold for granting a building's free unit differed: Android compares against raw cost, while PS4 compared against cost adjusted by house bias. PS4 protocol-13 network games now use normal Android's raw-cost rule; protocol 12 retains the preview's bias-adjusted rule, and PS4 single-player keeps its existing behavior. A biased-price case reproduces the former grant/no-grant discrepancy. This is relevant when that building rule executes, not proof that it triggered in the reported mission.
- The radar notification's dirty-region condition still used the desktop active-radar restriction on PS4. PS4 now follows Android's notification path, so a ping/target box is not gated differently there. The notification rendering code itself contains no scenario-RNG draw; a missing visual alone is not evidence of a simulation desync.
- PS4 now records the existing bounded histories of random draws, queued/executed events, missions, targets and animations during multiplayer. It adds no extra RNG draws and changes no wire messages or Android protocol. Caller addresses in these reports are raw identifiers, not cross-build symbol names.
- A detected mismatch logs the compared frame and both CRCs. Its detailed `SYNC_H…LOG` report is automatically copied to `USB:/opents-ps4/exports/desync/`. The internal original remains in `/data/opents-ps4/user/`. Missing USB or an export failure does not discard the internal report. Exports accept only the report path/name and exclude profile keys.

## Validation and limits

The preserved 0.5.2 hosted PS4 engines completed the first GDI co-op mission opening through simulation frame 1800. All 72 shared state samples matched through frame 1792. This is a same-platform baseline, not Android crossplay. The previous frame-180 check ended before the normal frame-256 startup checksum suppression expired, so that earlier check established launch only.

The reported physical Android/PS4 desync has not yet been reproduced in the lab. Do not describe these candidate compatibility fixes as a confirmed resolution. Use the new diagnostic reports to identify the first actual differing state if it recurs. A different minimap camera rectangle is expected when players have different views; shared campaign events and unit orders must still agree.

The final 0.5.3 hosted pair also reached frame 1800; all 72 shared state samples matched through frame 1792, with both engines exiting normally. Focused math and USB report export/fallback tests passed, and the native executable passed startup/layout/import audits. This still does not run an Android peer.

Focused regression results and final build/test receipts are retained under `evidence/desync-053-*` and `evidence/engine-053-*`.

## Installation and next physical test

Install the new private PKG using GoldHEN's Package Installer. It uses the existing 0.5.2 title ID `OTPS40024`, with app version `00.57`; allow the installer to replace that app. There is no need to delete game data or saves. Earlier PKG files remain preserved. No firmware change is required.

The installed name is **OpenTS-PS4 (C&C TS & FS)**, with the original Tiberian Sun cover icon. This package also includes the explanatory download errors requested after 0.5.2; `0x8095F00E` now explains the clock/certificate issue directly.

Keep USB inserted. For normal Android 1.4.3/1.4.4, select **Android 1.4.3 / PS4 (13)** on PS4, and use matching language/game files/expansion state. Start Co-Commanders GDI mission 1, let the opening scripted sequence finish, then test the marker, selection, movement and firing. If it desyncs, retain:

- `USB:/opents-ps4/logs/opents-ps4.log`
- `USB:/opents-ps4/exports/desync/SYNC_H…LOG`
- Android's existing `SYNC_H…LOG` from its configured user folder, if available, plus which device hosted and what happened immediately before the error.

Android itself does not need an update for this test. The user has no speakers; sound is not required to observe synchronization. A passing local test does not certify physical PS4/phone crossplay or complete campaign progression.

Game data belongs at `/data/opents-ps4/data`, or `USB:/opents-ps4/data` for manual USB use. Existing setup imports and downloads continue to use those locations.
