# Install and test the private boot test

This PKG has passed build and extraction checks only. The developer has not installed or run it on a PS4. Compatibility with the user's PS4 Pro firmware and homebrew environment is unknown. No firmware change is needed or requested by this project.

1. On your console, record **Settings → System → System Information → System Software**, plus your GoldHEN/homebrew version. Keep your current firmware.
2. Copy `IV0000-OTPS40001_00-OPENTSPS4BOOT001.pkg` to the root of a USB drive your existing homebrew package installer can read.
3. Use the package installer already available in your enabled homebrew environment (commonly GoldHEN's **Debug Settings → Package Installer**; menu names can differ). Select only this boot-test PKG. If the installer rejects it, record the error instead of updating firmware.
4. Launch **OpenTS-PS4 Boot Test** from the home screen. Expect a dark diagnostic screen with a border, output size, controller state, input activity, data status and frame counter. This application has no campaign or skirmish menu.
5. Connect a DualShock 4, press buttons and move the sticks. Photograph the screen and note the raw button/axis numbers. Try disconnect/reconnect. Options exits when SDL supplies a mapped Start button; if unmapped, use the normal PS button / Close Application flow. USB keyboard Escape also exits if the platform supports it.
6. Retrieve `/data/opents-ps4/boot.log` using your existing homebrew file-access method. Logging opens this file with overwrite on every launch. If the directory is not writable, the screen reports file logging unavailable and diagnostics go to stdout only. Do not assume a missing log means the app never launched.

Data is optional for this milestone. To test detection, place your own legitimately obtained game files in one of these directories:

```text
/data/opents-ps4/data/
/mnt/usb0/opents-ps4/data/
/mnt/usb1/opents-ps4/data/
/app0/data/                    (read-only packaged location; not supplied here)
```

For USB testing, create `opents-ps4/data` on the drive. The check looks for nonempty regular `tibsun.mix` and `local.mix` files, ignoring case, in the same directory. The first directory containing both is selected. The diagnostic remains usable with no data. No archive is opened by the boot test; a positive check does not confirm a complete game installation. Nothing is copied from USB or deleted.

Record:

| Test | Observation to return |
|---|---|
| Installation | Firmware, homebrew version, success or exact error |
| Launch | Screen appears, freeze/crash, time before failure |
| Video | Reported size, TV mode, border visible, clipping/stretching |
| Controller | Wired/wireless, name/IDs in log, buttons and axes update |
| Reconnect | Disconnected state, recovery, multiple-pad behavior |
| Data | Directory used and missing/found transition |
| Log | File exists, complete contents, write failure if any |
| Exit | Options mapping or Close Application result |

4K output, touchpad, rumble, audio, saves, USB mouse, networking and actual gameplay are not validated or implemented by this boot test. PS4 Original/Slim are intended future targets, not tested supported devices.
