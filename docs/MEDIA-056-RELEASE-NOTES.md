# OpenTS-PS4 0.5.6 — Cutscene and menu timing test

Private, unpublished PS4 test. Retains the working 0.5.5 Android 1.4.4 crossplay correction. No Android source, APK, release, game data, saves or console firmware is changed.

## Changes

- **Menu/results timing:** the OpenOrbis SDK's musl header and libc++ steady clock use clock ID 1. The PS4 kernel library exports that call directly; FreeBSD assigns 1 to a virtual CPU clock and 4 to the monotonic wall clock. PS4 now translates SDK clock requests to the native clock IDs, preserving the kernel monotonic epoch and nanosecond units. This addresses the idle/cursor-dependent timing path used by menus, results animations and movie pacing. `PS4_CLOCK_CHECK` records a short idle comparison on the next console launch; physical timing acceptance remains required. [Native clock identifier reference](https://github.com/freebsd/freebsd-src/blob/stable/9/sys/sys/time.h#L237).
- **Movie colours:** allocate and initialize all 65,536 colour-table entries. The old allocation had only 65,534 entries and initialized only the lower half. Flagged/transparency entries could read uninitialized memory; the last two values accessed beyond the allocation. PS4 now gives those entries deterministic transparency markers, retaining every existing opaque RGB555-to-framebuffer colour mapping.
- **Results presentation:** explicitly present newly drawn score-screen frames, without depending on cursor movement to cause another screen update.
- **Black screen at launch:** avoid repeatedly embedding the same large historical desync reports before video initialization. Verified existing USB copies are recognized, and a small internal receipt records successful archival. When USB is detached, already archived reports are not replayed. Internal originals remain available. New reports still receive the main-log fallback.
- **USB reports:** verify the copy by reading it back. A valid copy is retained if fsync/close cannot confirm durability, with error codes logged and the internal original preserved. Incomplete or mismatched copies are rejected.

## Validation and limits

The old colour-table heap-buffer-overflow was reproduced under AddressSanitizer. Exhaustive checks of all 65,536 values pass after the change under AddressSanitizer/UBSan. Idle sleep and condition-variable timeout tests pass through the clock adapter without mouse input. Framebuffer tests pass for padded strides, RGB/BGR output, movie cropping, cursor compositing and scaling.

Captured frame 20 from the Westwood logo, title animation and GDI introduction matches an independent FFmpeg decode: zero differing pixels in each 640x400 frame. These are sampled host frames, not a complete scan of every cutscene or physical PS4 framebuffer capture. Startup checks with the recovered reports pass with USB attached and detached, without repeating the embedded report payloads. The accompanying evidence records the end-of-battle stationary-cursor check and native package audits.

## Install and test

Install **`OpenTS-PS4-0.5.6-media-test.pkg`** using GoldHEN Package Installer. It updates title ID OTPS40024 to app version 00.60 and retains **OpenTS-PS4 (C&C TS & FS)** and its original case-art icon. Keep Android 1.4.4 installed unchanged.

Keep existing game files: **`/data/opents-ps4/data`** internally, or **`USB:/opents-ps4/data`** for a USB installation. Downloads/imports install into the internal path automatically. Movies remain optional; installed movies do not need to be downloaded again.

Check launch to the main menu, button response with the pointer stationary, cutscene playback, and the end-of-battle tallies without moving the cursor. Keep the new `USB:/opents-ps4/logs/opents-ps4.log`; without USB, the log remains at `/data/opents-ps4/user/menu.log`. If pixels remain, a photo or short clip identifying the movie/frame will distinguish a decoder issue from console display behavior. No physical console testing is claimed.
