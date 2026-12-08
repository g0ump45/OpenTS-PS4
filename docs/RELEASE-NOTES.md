OpenTS-PS4 0.1 — private diagnostic boot test

Built with OpenOrbis v0.5.4 and LLVM 18. Includes a native PS4 ELF/OELF/eboot and homebrew PKG, SDL2 software diagnostic screen, aspect-fit scaling, controller identity/raw input logging and candidate game-data detection.

This is not a playable game. No PS4 hardware testing has occurred; firmware/homebrew compatibility is unknown. Audio, campaigns, skirmish, saves, touchpad and multiplayer are not integrated. See the source README and docs/INSTALL-TEST.md before testing.

Host checks cover dummy-video boot, an SDL synthetic controller and data fixtures. Package extraction and eboot byte comparison passed. Checksums and build/test evidence are included. Existing Android/PortMaster/RISC-V builds remain untouched.

Assets contain no original game data or console firmware. Source includes the preserved PortMaster snapshot and the new boot-test implementation. Keep this development work private.
