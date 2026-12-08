OpenTS-PS4 0.3 — private audio and gameplay test

Added an SDL2 output device for the engine's real 48 kHz stereo mixer, with callback/sample diagnostics, safe sample handling and orderly pause/stop/close behavior. Networking remains disabled.

Local Linux validation using the PS4 frontend navigated through the real menus and started both a campaign and a skirmish. They advanced to simulation frames 360 and 396, displayed battlefields, produced nonzero gameplay PCM audio and exited with status 0. Fixed the campaign quit assertion caused by inactive objects retaining renderer references. Audio lifecycle, sample sanitization and unavailable-device checks also passed.

The native PS4 engine and homebrew PKG built successfully and passed package extraction/executable/module checks. No physical PS4 execution or sound output has been tested. Firmware, HDMI audio, DS4 behavior, extended gameplay and saves remain unverified.

See docs/PLAYTEST.md for installation, complete game-data requirements and log collection. Development title ID OTPS40003, app version 00.30, separate from the earlier preserved builds. Source/work and this unpublished draft remain private. No original game archives or console firmware are included; the work bundle contains short local validation recordings.
