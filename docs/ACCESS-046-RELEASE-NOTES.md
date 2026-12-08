# Private GoldHEN USB Access Test 0.4.6

## What changed and why

The user's 0.4.5 photograph shows successful opens of `/` and `/data`, but ENOENT (`0x80020002`) for `/mnt`, all `/mnt/usb0..7`, and all candidate `/usb0..7` directories. USB writes were consequently not attempted. Internal write/read-back succeeded. The user installed these PKGs from the same attached FAT32 drive. The installer therefore sees the drive, while this app does not see the expected mount tree. Values are transcribed in `evidence/hardware-usb-mount-045.json`; the original photograph is not distributed.

This candidate requests the existing GoldHEN SDK's current-process access setup before probing storage. It uses the public **VERSION (0)** and **JAILBREAK (2)** commands through the SDK calling convention, with the SDK's backup structure. The names and implementation are from the [official header](https://github.com/GoldHEN/GoldHEN_Plugins_SDK/blob/bcea3c7ef01dac6d7f9f49ebf9e90fe66d86f5f7/include/GoldHEN.h), [command wrapper](https://github.com/GoldHEN/GoldHEN_Plugins_SDK/blob/bcea3c7ef01dac6d7f9f49ebf9e90fe66d86f5f7/source/GoldHEN.c) and [syscall wrapper](https://github.com/GoldHEN/GoldHEN_Plugins_SDK/blob/bcea3c7ef01dac6d7f9f49ebf9e90fe66d86f5f7/source/Syscall.c). MIT notices and the original header are retained.

The request is skipped if `/mnt` already opens. Otherwise, the API version is queried, and negative/unavailable, zero, older or unknown-format versions prevent the access request. A recognized version allows one request. Its result and errno are recorded, then `/mnt` is opened again and the USB paths are tested. A success return is not treated as proof of accessible mounts; the actual directory and file outcomes remain separate.

## Scope of the access request

If granted, GoldHEN changes this **calling process's runtime credentials and filesystem view**. That access is broader than an individual USB directory; this app uses it only to probe the documented directories and append/read diagnostic reports. The backup remains in memory and is not logged. The app idles until closed through the PS menu; no access change is installed for future launches of older builds.

The build uses the user's already running GoldHEN, not a new exploit payload. It contains no firmware offsets, arbitrary kernel writes, process-memory commands or PRX injection. It does not update firmware/GoldHEN, mount volumes, reformat storage, alter persistent console settings or modify unrelated files. Existing diagnostic files are appended. Older probe builds remain unchanged and do not acquire this behavior automatically.

## Install and report

Install **`OpenTS-PS4-0.4.6-usb-access-test.pkg`**, separate title **`OTPS40014`**, version `00.46`. Keep the same USB attached before launch. No game data is needed. The persistent screen now includes:

- **MNT BEFORE / MNT AFTER:** the actual directory-open result on either side of the API request.
- **SDK:** the reported API version, or NOT NEEDED when `/mnt` was already accessible.
- **ACCESS REQUEST / ERRNO:** returned status, or NOT CALLED if the version/access gate skipped it.
- The selected destination, write/read-back result and sixteen directory/file candidates.

Take a photo of the complete screen, then close from the **PS menu**. If a USB destination and verified read-back appear, the report is **`OpenTS-PS4-USB-TEST.log` at that drive's root**. Otherwise the internal fallback remains `/data/opents-ps4/user/launch-probe.log` if writable. This build does not establish USB success until the console result is observed.

## Validation and limitations

Host tests check the exact SDK command set, skip when `/mnt` already works, unavailable/unsupported version responses, denied requests, an accepted request with `/mnt` still unavailable, and an accepted request with observed access. Additional fixtures cover destination selection, inaccessible/unwritable roots, fallback/read-back and state passed to the persistent renderer. Native build, single-interpreter layout, process parameter/entry/alignment and package extraction checks passed. The host-rendered panel was inspected for legibility.

**The new SDK call has not been tested on this PS4.** Only the prior direct display and internal logging are user-confirmed. The full engine, SDL, DS4, audio and campaign remain physically unverified. The source/package remains private and unpublished.

Build with `OO_PS4_TOOLCHAIN` set and `bash scripts/build-access-probe.sh`. Full-engine game data still belongs at **`USB/opents-ps4/data/`** or **`/data/opents-ps4/data/`**, as described in [the data guide](GAME-DATA.md); this standalone probe needs none.
