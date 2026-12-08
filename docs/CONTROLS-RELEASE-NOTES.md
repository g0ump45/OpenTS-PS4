# OpenTS-PS4 0.4 - private DualShock 4 controls test

Adds a direct OpenOrbis DualShock 4 reader and an RTS controller layout: cursor movement, camera pan, Cross clicks/drag selection, Circle cancel, precision/additive modifiers, zoom, ready-building placement, deploy/stop, groups/base and Options. The reader replaces neutral values every sample and cancels held input on disconnect/focus loss. Reconnection requires neutral input before controls resume. PS4 button labels, separate saved mappings and an on-screen DS4 guide are included. Restored computed rectangle corners/validity fix a 16-pixel campaign targeting mismatch in the imported engine; both full engines were rebuilt with the correct geometry layout.

The source, native ELF/OELF/eboot, separately titled homebrew PKG, logs, screenshots and local validation audio are included in the private source/work delivery. See `docs/CONTROLS-RESULTS.md` for the exact completed local checks and `docs/DUALSHOCK4.md` for installation and buttons.

**No physical PS4 controller, installation, campaign or sound testing is claimed.** Hardware behavior, firmware compatibility, all commands, long sessions, mission completion/progression and save/load remain unverified. Networking is disabled. No original game archives, credentials or firmware are supplied.

Install the separate Controls Test application (title ID OTPS40004, version 00.40), supply complete game data and begin with the safe display layout. Keep the existing homebrew-enabled firmware. Collect `/data/opents-ps4/user/menu.log` after a console test.

All 43 previous distribution files, including the 0.1/0.2/0.3 builds, and all 1,423 original external PortMaster source files were verified unchanged. This release stays an unpublished draft in the private repository.
