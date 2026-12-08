# Verification results — 8 December 2026

Native PS4 build: OpenOrbis v0.5.4, Clang/LLD 18, WSL2 Ubuntu 24.04. Native executable is ELF64 little-endian x86-64 PIE. SDK conversion produced OELF and eboot; PkgTool generated the homebrew PKG. The package was extracted and its eboot compared byte-for-byte with the build output. SFO title, content ID and app version were inspected. Checksums are in `evidence/SHA256SUMS.txt`.

Host execution: existing WSL `OpenTS-Display-Build`, SDL 2.0.20, dummy video driver. Five frames completed with no controller and no game data. A separate run used an SDL virtual controller with six axes and sixteen buttons plus non-game test fixture files. The button-down event was logged, an axis was set, and both data candidate files were detected. A diagnostic screenshot was captured and inspected for readable text and aspect-fit placement. This is not a DS4 or PS4 hardware test.

Platform tests passed for 800x600-to-1080p letterboxing, 960x540-to-4K scaling, 5:4 output letterboxing, invalid sizes, common DS4 IDs versus a non-DS4 ID, missing directory, empty files, case-insensitive names and rejection of a directory named like a game archive. Fixture contents are arbitrary and explicitly do not validate MIX data.

Representative engine C++ probes failed against the SDK: missing C++20 `<ranges>` and C/POSIX/runtime declarations block the current Linux platform code. The existing PortMaster C video layer and all three LZO C files compiled successfully to PS4-targeted object files. These are compilation checks, not runtime tests. Evidence is in `evidence/engine-audit.txt`.

No physical console, installer, HDMI, real DualShock 4, audio output, saves, campaign, skirmish, multiplayer or firmware compatibility was tested. No console firmware was modified. The first console test must establish whether this homebrew package installs and launches on the user's existing PS4 Pro environment.

Original build files remain in place, with a separate manifest and final checksum comparison. Engine import hashes match the local source snapshot. GitHub work is restricted to the new private repository and an unpublished draft release.
