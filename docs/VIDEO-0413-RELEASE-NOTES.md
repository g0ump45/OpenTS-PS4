# Fast Scale Test 0.4.13

The supplied 0.4.12 PS4 log establishes the bottleneck: mission frame preparation is consistently about 25.9 ms, with roughly 5-8 ms in the SDL framebuffer update, and the engine reports average gameplay FPS 26. The smaller install is running GDI1A.MAP successfully. Menus also incur high composition cost. Raw hardware evidence and aggregate statistics are retained separately; aggregate samples include loading and movies.

The PS4 32-bit framebuffer path now uses a dedicated nearest-neighbour scaler built with the engine, replacing the SDK scaled blit for the main image and battlefield zoom. It caches all RGB565 colour conversions and horizontal source coordinates, and copies repeated source rows during upscaling. The logical-resolution conversion surface is bypassed on this fast path. Only letterbox borders are cleared, because every destination pixel is overwritten by the main frame. Cursor alpha blending remains on the existing SDL surface path. Non-32-bit output retains the previous surface conversion/scaling fallback. The working SDL window update, USB logging, game simulation, audio, controls and saves are retained. No renderer queue or firmware changes are involved.

Install OpenTS-PS4-0.4.13-fast-scale-test.pkg and launch **OpenTS Fast Scale Test 0.4.13** (OTPS40021, package version 00.53). Existing game files `/data/opents-ps4/data` and saves/settings `/data/opents-ps4/user` are reused. No download or movie installation is needed. Manual USB data belongs in `/mnt/usb0/opents-ps4/data`.

Compare menu/cursor movement and the same mission with 0.4.12. Leave each running for at least 15 seconds, then send USB `/opents-ps4/logs/opents-ps4.log` if it remains slow. The five-second PS4_VIDEO_TIMING records now measure the cached scaler's preparation time. A steady 60 FPS is not promised; console performance acceptance is pending.

Validation: same-machine 1080p benchmark against the exact 0.4.12 presenter, with matching compiler options and dummy update (not a PS4 FPS measurement). Pixel regressions cover RGB/BGR output, padded pitch, resize, letterbox/input mapping, cursor transparency, crop, zoom and cleanup. Dedicated scaler checks include negative/clipped destinations, up/downscaling, changed RGB/BGR/ARGB formats, independent main/zoom plans and source bounds. Full host menu and first-campaign checks retain the fatal renderer API guard. Native executable/package, early logger and video imports are audited. No physical test is claimed for 0.4.13.

The benchmark baseline is engine/platform/portmaster/video.c at commit 345c9e763d8fcce3b8e1fa88c6a66b2da7b35b79. The raw timing report is evidence/video-0413-benchmark.txt.

Android feature coverage is tracked separately in ANDROID-PARITY.md. This performance build does not enable the missing network transports or claim full Android parity.
