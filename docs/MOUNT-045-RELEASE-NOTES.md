# Private USB Mount Check 0.4.5

## Hardware evidence

The user's photo confirms that 0.4.4 displayed its persistent direct-VideoOut screen. Internal logging at `/data/opents-ps4/user/launch-probe.log` reported WRITE OK, READ BACK VERIFIED, fsync `0x00000000` and open handle `0x0000000F`. All four tested USB0/USB1 folder/root file opens returned `0x80020002` (ENOENT). The user confirms FAT32, connected before launch and left attached, and installation of the PKG from this same drive. This establishes that the console can read the USB while our app could not access those file paths. It does not establish the cause, prove drive failure, or prove that USB is absent globally.

The photo's values are transcribed in `evidence/hardware-usb-results-044.json`. The original room/console photograph is not included in the repository or release. This is user-performed hardware evidence; no physical test by the development agent is claimed. Engine, SDL, DS4, audio and campaign hardware verification remain outstanding.

## Install and test

Install **`OpenTS-PS4-0.4.5-usb-mount-check.pkg`**, title **`OTPS40013`**, version `00.45`. Keep the same USB connected. No game data is needed. Results remain on screen until the application is closed through the **PS menu**. Take a photo of the complete table.

Directory discovery runs in main after SDK runtime initialization, rather than relying on filesystem access before the C runtime. The left table checks `/mnt/usb0` through `/mnt/usb7`. The right checks candidate aliases `/usb0` through `/usb7`; these are probes, not a claim that this firmware supplies those aliases. The header also shows directory-open results for `/`, `/mnt` and `/data` from the application's filesystem view.

- **DIR OPEN:** direct `sceKernelOpen` with the Orbis directory flag, followed by closing the handle. Nonnegative values are opened descriptors; `0x8002...` values are errors.
- **FILE OPEN:** append/create of `OpenTS-PS4-USB-TEST.log` directly inside an existing, successfully opened USB directory. A write is attempted only while no earlier candidate has opened successfully. Later candidates are still checked read-only for directory visibility.
- **NOT TRIED:** file creation was skipped because the directory could not be opened or a prior destination was selected. It does not independently establish a write failure.
- **INTERNAL:** no candidate USB test-log file opened, so logging fell back to `/data/opents-ps4/user/launch-probe.log`.

The selected report receives a fresh marker and is read back. Internal logging retains the complete candidate directory/write codes. If an alias or higher USB index succeeds, the full chosen path is shown on screen; look for `OpenTS-PS4-USB-TEST.log` in that drive's root after closing the app.

If all USB directory probes fail while the package installer still sees the same drive, that supports a difference in filesystem visibility/access between the installer and our app. It is not a reason to reformat the drive. This build gathers evidence only: it does not create mount roots, mount volumes, change credentials or permissions, invoke an exploit/elevation payload, or modify firmware/GoldHEN/settings. No automatic access change is attempted.

## Validation

Host cases cover USB0, USB7, alternate aliases, no visible USB, a visible but unwritable USB, skipping a failed candidate for a later writable one, all visible roots with only one write attempt, and total destination failure. They check root-directory gating, read-back and the measured state passed into the persistent screen. The host-rendered image was inspected; its codes are fixtures, not console results.

![Host-rendered mount table with simulated inaccessible USB roots](../evidence/mount-045-host.png)

Native executable layout and package extraction checks passed. The 0.4.5 mount behavior has not been physically verified; the renderer follows the now user-confirmed 0.4.4 display path. Source and packages remain private, unpublished and separate from older builds.

Build with `OO_PS4_TOOLCHAIN` set and `bash scripts/build-mount-probe.sh`. Full-engine game data remains at **`USB/opents-ps4/data/`** or **`/data/opents-ps4/data/`** under the [existing instructions](GAME-DATA.md); successful console data access is not inferred from these probes.
