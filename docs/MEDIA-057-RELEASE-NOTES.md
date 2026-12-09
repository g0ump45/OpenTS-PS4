# OpenTS-PS4 0.5.7 — Odd-width cutscenes and launch logging

Private, unpublished PS4 test. Android 1.4.4 remains unchanged, and the working crossplay corrections from 0.5.5 are retained.

## Changes

- **Cutscene pixels:** fixed decoder row steps at odd surface widths. The console log shows an 853x480 game surface: its 16-bit row pitch is 1,706 bytes. Several movie commands rounded that down to 1,704 bytes, placing pixels in the wrong positions. PS4 now preserves the complete byte pitch in the normal and alternate/table decoder paths. The 0.5.6 test used a 640-pixel surface and missed this defect.
- **Launch delay:** removed O_SYNC from the shared stdout/stderr descriptor. Unbuffered diagnostic messages still go directly to the selected USB/internal log, while explicit stage boundaries are synced. Previously every small printf forced synchronous storage I/O during engine initialization.
- **Old logs:** copy only new bytes from internal logs to the USB archive instead of appending their complete history at every launch. The internal originals and previous USB archives are retained.
- **Startup feedback:** show a loading message once the video surface is ready. Stage records now include elapsed and step times; movie start and first-frame records identify the remaining pre-intro wait if it persists. This cannot measure time spent in the console loader before application code starts.

## Validation and limits

The production decoder reproduced the odd-width failure. At frame 20, the old 853-pixel layout differed from an independent FFmpeg decode by 4,586 pixels in the Westwood logo, 16,157 in the title animation and 16,758 in the GDI introduction. After the stride correction all three have zero differing pixels. The isolated decoder regression passes at widths 640, 852, 853, 854, 855 and 1280 for 4x4 and 4x2 blocks under AddressSanitizer. Later movie-frame comparisons and final native/source/package audits are included in the evidence.

Logging checks verify live output before process exit, rejection of per-write O_SYNC, incremental archival across three launches, USB selection and internal fallback. The previous logger fails the new O_SYNC regression. These are host checks, not a measured PS4 launch-speed improvement. The user's 0.5.6 console log confirms that the earlier clock correction works (about 20 ms elapsed during a 20 ms idle sleep), so that correction is retained.

## Install and test

Install **OpenTS-PS4-0.5.7-media-test.pkg** over the existing app using GoldHEN Package Installer. Title ID OTPS40024 updates to app version 00.61; the installed name **OpenTS-PS4 (C&C TS & FS)** and case-art icon are retained.

Keep game data and saves unchanged. Data belongs at **/data/opents-ps4/data** internally or **USB:/opents-ps4/data**; downloads/imports install to the internal path. Movies remain optional and do not need reinstalling.

Test launch through the Westwood intro, then the title and campaign movies. Keep **USB:/opents-ps4/logs/opents-ps4.log** if the launch delay remains; without USB it is **/data/opents-ps4/user/menu.log**. No physical testing of 0.5.7 is claimed, and no firmware or Android changes are required.
