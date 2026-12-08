# Private USB Path Probe 0.4.3

The user reports Launch Probe 0.4.2 displayed **“main reached, log opened”**, but no report appeared on USB. This establishes execution reached main on the user's PS4 Pro, firmware 11.00, GoldHEN 2.4b18.9. The selected path and successful writes were not reported by 0.4.2, so it does not establish a successful USB write or identify where that report went. Internal fallback is a plausible explanation, not a confirmed diagnosis. No engine, SDL, DS4 or audio success follows from the launch probe result.

## Next test

Install **`OpenTS-PS4-0.4.3-usb-path-probe.pkg`**, separate title **`OTPS40011`**, version `00.43`. Insert a writable USB before launch. No game data is needed. A black application surface is expected; close through the PS menu.

After the entry notification, the main notification explicitly identifies **USB0 FOLDER**, **USB0 ROOT**, **USB1 FOLDER**, **USB1 ROOT**, **INTERNAL** or **NONE**, and shows the exact path. It separately reports whether the writes succeeded and whether a fresh marker was read back. Another notification shows native open results for each attempted path and the final fsync result. Nonnegative open results are file descriptors; negative results are shown in hexadecimal. “Not tried” means a previous candidate opened successfully.

Try paths in this order:

1. `/mnt/usb0/opents-ps4/logs/launch-probe.log`
2. `/mnt/usb0/OpenTS-PS4-USB-TEST.log` (USB root, bypasses nested folder creation)
3. `/mnt/usb1/opents-ps4/logs/launch-probe.log`
4. `/mnt/usb1/OpenTS-PS4-USB-TEST.log`
5. `/data/opents-ps4/user/launch-probe.log` (internal)

If the message says **INTERNAL**, no USB log is promised: report that message and the USB error codes. If USB ROOT succeeds, look directly in the root of the drive for `OpenTS-PS4-USB-TEST.log`. If it says USB and read-back VERIFIED but the report is absent on the computer after closing the application, report the exact selected path; this shows a discrepancy between the application's filesystem view and the drive being inspected. Read-back is not a guarantee against drive removal, storage failure or looking at a different USB volume.

The probe appends and preserves existing files. It uses direct kernel I/O before the SDK runtime and retains the corrected single-interpreter executable layout. A report-open result alone is no longer described as proof of a written report. The original 0.4.2 probe source and packages remain intact.

## Checks and limits

Host fixtures run the exact probe source against mocked kernel entry points backed by real temporary files. They cover all five destination choices, partial writes, write failure, all paths failing, exact destination labels, error reporting and marker read-back. Native ELF/OELF layout and package extraction are checked. The new 0.4.3 package has not been physically tested.

Build with `OO_PS4_TOOLCHAIN` set, then `bash scripts/build-path-probe.sh`. For the host fixture: `clang -std=c11 -Itests/path-probe-shim tests/path_probe_test.c -o /tmp/path-probe-test && /tmp/path-probe-test`.

For the full engine, game data still belongs at **`USB/opents-ps4/data/`** or **`/data/opents-ps4/data/`**, with the complete data directly inside the folder; see [the game-data guide](GAME-DATA.md). Saves remain at `/data/opents-ps4/user`. This probe does not alter firmware, settings, saves or game data. Source and artifacts remain in an unpublished draft in the private repository.
