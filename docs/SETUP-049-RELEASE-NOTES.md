# OpenTS-PS4 0.4.9 - Private Game Files Fix

The user's 0.4.8 test reached the first-run menu, detected a connected DS4 and wrote the USB log. It reported flickering setup text and HTTPS send failure 0x8095F00C (unknown CA).

This build draws into one of two linear VideoOut buffers, submits a vertical-sync flip, waits for completion and then reuses the retired buffer. It does not redraw unchanged views. The native test fixture checks that displayed pixels are never modified between flips and that a pending/front buffer is never reused for drawing.

HTTPS now loads an embedded, pinned 113-certificate Mozilla/curl root bundle through the SDK SslPem API, with full CRLF records and retained lifetime. Certificate, hostname, validity-date and known-CA verification remain enabled. Keepalive is requested to preserve custom trust on affected native paths. Initialization failures do not leave a half-ready HTTP context. Errors include their exact code on screen and in USB logs.

## Install and test

1. Install OpenTS-PS4-0.4.9-game-files-fix.pkg with the USB connected. This separate title is OTPS40017, content IV0000-OTPS40017_00-OPENTSPS4ENGN009, version 00.49. Old apps/builds are preserved.
2. Launch it and check that text stays stable when idle, selecting rows and showing progress.
3. Select English, Download freeware game files, then Game + campaigns + music - 147 MB. Allow 1 GB free internally. All mission maps and music are included; the larger 1.24 GB choice adds optional movies and needs about 3 GB free. Movie sources can be slow.
4. The app creates and installs files directly into /data/opents-ps4/data, using checked staging files. It records English, clears the pending-install marker and offers Start game. No PC file copy is required for this flow. Saves/settings remain separate at /data/opents-ps4/user.
5. If anything fails, the error stays on screen. Retrieve USB/opents-ps4/logs/opents-ps4.log (or USB/OpenTS-PS4.log) after closing the app. Do not remove USB while running.

The base/campaign/music URLs now use the verified CNC Communications mirror, with the same pinned lengths and SHA256 as before. Full movie downloads and language packages retain their existing pinned sources. Real downloaded installers are decoded as data, never executed. No game assets are bundled in this PKG or uploaded with source/work.

## Verification limits

Local checks cover real English package download hashes, bounded LZMA extraction and per-file CRC/length, the menu's actual installation flow and destination, folder/ZIP imports, cancellation, safe file policy, pending-install gating, certificate loading/verification/keepalive API contracts, HTTP resume/redirect/error cases and visible-buffer ownership. The fresh 15-file core installation reaches the Tiberian Sun artwork menu with nonzero music output in the host engine. All 18 full-install files, including movies, match CRC/length; reinstalling core preserves existing English movies. Native ELF/PKG checks are retained under evidence.

Desktop HTTPS and API fixtures do not reproduce PS4 TLS cryptography or TV scanout. The fixes target the measured hardware failure but still require the user's PS4 test. No console firmware or GoldHEN changes are made. The existing current-process access helper remains the previously confirmed USB method. This release stays private and unpublished.

See GAME-DATA.md and SETUP-DEPENDENCIES.md for installation paths, logging, certificate provenance, source references and licenses.
