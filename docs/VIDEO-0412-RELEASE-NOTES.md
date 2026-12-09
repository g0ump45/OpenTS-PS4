# Frame Rate Test 0.4.12

The user reports 0.4.11 now runs on PS4, with severe slowdown in both menu and missions. The USB is not currently attached to the PC, so current console timing is unavailable.

Two presentation costs are addressed. Previously the SDL scaled blit converted RGB565 game pixels to the display format while scaling to 1080p. The new path converts once at logical game resolution into a reusable surface matching the output format, then scales between matching formats. This retains the working framebuffer path and avoids the renderer assertions. RGB/BGR pixels, padded pitch, resizing, letterbox/input mapping, transparent cursor, movie crop and zoom are checked. Output format changes recreate the staging surface safely.

The frame limiter previously measured its interval from completion of the blocking SDL PS4 VSYNC update. It now measures from presentation start, so a completed display wait does not trigger another full frame interval. Game simulation speed is unchanged. No frame rate is forced or promised.

Every five seconds of presentation the USB log receives PS4_VIDEO_TIMING with observed presentation fps, composition milliseconds and SDL update milliseconds. This applies to menus and missions. Update time includes the SDK framebuffer copy and VSYNC wait. It distinguishes scaling cost from display wait and other engine work. Only aggregate timing is logged, without per-frame USB writes.

Install OpenTS-PS4-0.4.12-frame-rate-test.pkg and launch **OpenTS Frame Rate Test 0.4.12** (OTPS40020, package version 00.52). Existing `/data/opents-ps4/data` and `/data/opents-ps4/user` are reused. Do not redownload or install movies for this update. Manual USB game data belongs in `/mnt/usb0/opents-ps4/data`.

Compare cursor/menu movement and the same mission with 0.4.11. Leave the menu running for about 15 seconds, then play a mission for at least 15 seconds. If it remains slow, send USB `/opents-ps4/logs/opents-ps4.log`; the new timing records will guide the next change. No audio equipment is required.

Validation includes a same-machine host microbenchmark of 853x480 RGB565 to 1920x1080 BGR888, using the old 0.4.11 presenter and the new presenter with identical compiler settings. This measures conversion/scaling with a dummy update, not PS4 FPS. Raw timings are in evidence/video-0412-benchmark.txt. The baseline source is from commit 55f15ef1cf84d0d9620e059db0a2219b6e374baf. Full host menu and campaign checks exercise the renderer API guard. Native executable/package layout, early logger and both video objects' imports are audited. Host results cannot establish console performance; acceptance of 0.4.12 on PS4 is pending.

SDK reference: https://github.com/OpenOrbis/SDL-PS4/blob/master/src/video/ps4/SDL_ps4video.c (window update copies framebuffer rows and submits/waits for VSYNC). No SDK binary or firmware changes are made.
