OpenTS-PS4 0.2 — private engine menu test

The full engine now builds and links natively with OpenOrbis v0.5.4 / LLVM 18. This release contains the PS4 menu-test PKG plus native executable/work artifacts and source.

Resolved SDK integration blockers include POSIX declaration visibility, unavailable source-location/range facilities and older libc++ INI lookup support. Added PS4 startup/data paths, writable user/log paths, software surface presentation and menu quit handling. Audio and networking are disabled for this milestone.

Local Linux validation using the PS4 frontend code reached the real game-selection screen, accepted a synthetic click into Tiberian Sun, displayed its main menu and exited normally. Screenshots and logs are included. The missing-data diagnostic path and SDK source-location assertions also passed. PKG extraction and embedded executable/module byte comparisons passed.

No physical PS4 testing has occurred. Firmware/homebrew compatibility, native display/controller behavior and gameplay remain unverified. See docs/ENGINE-INTEGRATION.md for installation, complete game-data requirements and log collection. Menu Test uses title ID OTPS40002, separate from the preserved OTPS40001 boot test.

Source/work remains private and this release remains an unpublished draft. No game archives, console firmware or credentials are included. Existing distribution files and other platform repositories remain unchanged.
