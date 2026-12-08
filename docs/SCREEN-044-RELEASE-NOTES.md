# Private USB Results Screen 0.4.4

Install **`OpenTS-PS4-0.4.4-usb-results-screen.pkg`**, separate title **`OTPS40012`**, version `00.44`. Insert the USB before launch. No game data is needed. After the initial notifications, the results stay on the television **without a timeout**, until the app is closed through the **PS menu**. Take a photo when convenient; no controller input is required.

The screen lists:

- Selected USB0, USB1, internal or no destination, with its full path.
- Write result, marker read-back result and fsync code.
- Individual open codes for USB0 folder/root, USB1 folder/root and internal storage.
- “NOT TRIED” when a prior candidate already opened successfully.

The probe retains the 0.4.3 log paths and fallback order. It appends existing reports; this change improves visibility and does not establish a fix for USB access. See [the path probe guide](PATH-043-RELEASE-NOTES.md) for the exact locations and result meanings. Report the codes as displayed rather than assuming why an attempt failed.

## Example and verification

**Host-rendered example with simulated error codes, not a PS4 capture:**

![Host fixture showing persistent internal fallback and simulated USB errors](../evidence/screen-044-host.png)

The 1920x1080 panel uses large text inside screen margins. The native implementation uses a single immutable linear framebuffer with direct VideoOut calls, following the installed OpenOrbis Scene2D sample's allocation, buffer registration and flip settings. It does not initialize SDL, pad, audio, the game engine or an external font library. The buffer stays allocated while the probe idles, so the results have no dismissal timer or redraw countdown.

Local checks cover all five destination choices, write failure, no destination, passing the same measured codes into the screen, stable repeated rendering, clipping/buffer guards, and the missing-destination layout. The host image was inspected for legibility. Native build, corrected interpreter layout, entry/process parameter/alignment and extracted executable/runtime module checks passed. **The new VideoOut screen has not been tested on the user's PS4.** If display setup fails, the probe retains the notification/log fallback and reports the screen error code instead.

Hardware evidence remains: the user saw “main reached, log opened” in 0.4.2 and believes 0.4.3 selected internal storage. The exact USB errors have not been obtained. Firmware is 11.00, GoldHEN 2.4b18.9 on PS4 Pro. No successful full engine, controller, audio or campaign hardware test is claimed.

Build with `OO_PS4_TOOLCHAIN` set and `bash scripts/build-screen-probe.sh`. Older packages/source and external PortMaster builds remain preserved. Source and packages stay in an unpublished private draft. No firmware or console settings are changed.

Full-engine game data still belongs at **`USB/opents-ps4/data/`** or **`/data/opents-ps4/data/`**; see [the folder guide](GAME-DATA.md). This probe does not need or modify game data or saves.
