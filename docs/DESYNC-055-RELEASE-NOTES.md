# OpenTS-PS4 0.5.5 — Android 1.4.4 walking compatibility test

Private, unpublished PS4 test. Android source, APKs and releases remain unchanged.

## Confirmed reproduction

The unchanged Android 1.4.4 ARM64 APK was installed in a read-only Android emulator overlay and connected by a temporary local UDP bridge to the PS4 hosted engine. No public room or profile was created. Both engines loaded GDI1A.MAP (Co-Commanders GDI Mission 1), protocol 13, seed 123456. The old walking code reproduced the console's failure: frame 905 reported a checksum mismatch for frame 901. Forty-four sampled states matched through frame 896. Paired full reports identified an infantry Y position of 16096 on Android versus 16097 on PS4 at frame 905.

The shipped ARM64 movement instructions retain the full 32-bit result of the floating heading conversion while converting it back to radians. PS4's old path first wrapped that value to a signed 16-bit facing. The source's direct floating-to-short conversion is undefined outside that short range; the different compiled behavior can move an infantry soldier by one lepton. This is a simulation difference, rather than evidence that the minimap or target box caused the desync.

## PS4 changes

- During Android-compatible network sessions, infantry walking explicitly retains the full integer heading used by the unchanged Android 1.4.4 ARM64 binary. Displayed facing, network protocol and checksum checks remain in place. The existing PS4 single-player walking path remains in use outside these network sessions.
- Match Android's missing-faction-intro behavior. An absent INTR1/INTR2 movie no longer causes PS4 to wait for a movie vote Android never sends.
- Retain USB logging and main-log report embedding. Standalone USB report export remains unreliable on the user's console; the embedded reports provide the confirmed fallback. Four previous reports were recovered from the supplied main log and restored to the user's USB.

## Validation

Movement regression checks and the native PS4 build pass. The corrected hosted PS4 engine and unchanged Android app completed frame 3600: all 128 shared state samples match through frame 3584, including unit counts and random-generator indices. The original frame-901 failure did not recur. Full paired logs and `evidence/desync-055-crossplay-result.json` record the comparison. These are emulator/host tests, not physical PS4 testing, and do not establish that every mission or multiplayer mode is desync-free.

## Installation and console test

Install `OpenTS-PS4-0.5.5-crossplay-test.pkg` with GoldHEN Package Installer. It retains title ID OTPS40024, installed title **OpenTS-PS4 (C&C TS & FS)** and the Tiberian Sun case-art icon; app version is 00.59. Keep Android 1.4.4 installed unchanged. No console firmware change is needed.

Existing downloaded/imported game data stays at **`/data/opents-ps4/data`** on the PS4. A USB installation uses **`USB:/opents-ps4/data`**. Downloads install into the internal path automatically. Movies are optional; do not reinstall game data just for this update.

With the USB inserted, retry Co-Commanders GDI Mission 1 against Android 1.4.4 using matching game data. Let the opening drop pods land, then test normal infantry movement. Keep `USB:/opents-ps4/logs/opents-ps4.log` after the test. If desync returns, retain that complete log even if `exports/desync` is empty; complete report contents may be embedded in it. Physical PS4 acceptance remains required.
