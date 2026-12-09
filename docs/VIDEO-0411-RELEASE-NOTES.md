# Surface Size Test 0.4.11

The supplied console log confirms 0.4.10 detected the installed game files and opened the new surface backend at 1920x1080. It then stopped at an assertion in SDL_GetRendererOutputSize because Video_Init still queried the absent renderer. The previous command-queue assertion was passed, but no menu frame was reached.

Use the output dimensions already maintained by PortMaster_RefreshVideo for engine initialization and resize detection. Both direct renderer-size calls are removed from the engine bridge, including a guarded resize query that would otherwise be skipped on PS4. Other platforms retain their renderer in the presentation layer. No assertions are disabled.

Install OpenTS-PS4-0.4.11-surface-size-test.pkg, then launch **OpenTS Surface Size Test 0.4.11** (OTPS40019, package version 00.51). Older apps remain available. Existing `/data/opents-ps4/data` is reused: no download or movies are needed. Saves/settings remain in `/data/opents-ps4/user`. For manual USB data use `/mnt/usb0/opents-ps4/data`. See GAME-DATA.md for downloads/imports.

Check visually for the game menu and cursor. Audio is not needed. If it stops, send the updated USB file `/opents-ps4/logs/opents-ps4.log`.

Validation includes the full host menu with smaller data and no movies, now linked with a fatal guard for any SDL_GetRendererOutputSize call. This catches the integration error that Linux SDL previously tolerated. Native import audits check both the presenter and engine bridge. Native executable/package are built; package layout and early USB logging are checked. Host results cannot verify PS4 scanout, and console acceptance of this build remains pending. No firmware changes or physical testing are claimed.
