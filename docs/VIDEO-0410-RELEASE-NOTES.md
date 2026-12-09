# Surface Menu Test 0.4.10

The supplied PS4 log confirms the smaller download installed successfully, then startup stopped at SDL's software-renderer viewport assertion before the first menu frame. This build bypasses that command queue using SDL window framebuffer surface blits. The engine readiness and resize checks now accept the surface backend. Scaling, RGB565 conversion, cursor blending and cropping remain supported.

Install OpenTS-PS4-0.4.10-surface-menu-test.pkg and launch **OpenTS Surface Menu Test 0.4.10**. This is a separate title (OTPS40018, package version 00.50); older builds remain installed. Existing game files at `/data/opents-ps4/data` are reused. No download or movie installation is needed. Saves/settings remain in `/data/opents-ps4/user`. Manual USB data goes in `/mnt/usb0/opents-ps4/data`. See GAME-DATA.md for first-run downloads/imports.

Check that the game menu and cursor appear. If startup still stops, retrieve `/opents-ps4/logs/opents-ps4.log` from the USB. Audio is not required for this visual check.

Validation: native executable/package built; targeted surface tests check RGB/BGR output, padded pitch, scaling, letterbox/input mapping, cursor transparency, crop, zoom and cleanup while forbidding renderer creation/drawing. The full host menu test uses the smaller installation without movies. Host checks use Linux SDL and cannot verify PS4 scanout. Console acceptance remains pending; no physical test is claimed for this build.

Relevant SDK implementation: [SDL-PS4 software renderer](https://github.com/OpenOrbis/SDL-PS4/blob/master/src/render/software/SDL_render_sw.c), [native framebuffer callbacks](https://github.com/OpenOrbis/SDL-PS4/blob/master/src/video/ps4/SDL_ps4video.c). No SDK binary or firmware changes are required.
