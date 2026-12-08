# Private USB Raw Reply Test 0.4.7

## User evidence and compatibility change

The 0.4.6 photograph shows `/mnt` before and after both `0x80020002`, SDK `0xFFFFFFFF`, errno `0x00000100` and **ACCESS REQUEST NOT CALLED**. Internal write/read-back work; all USB candidates remain inaccessible. This proves the version gate skipped the request. It does not show that the access request itself failed, because it was never executed. The photo's values are transcribed in `evidence/hardware-usb-access-046.json`; the original photograph is not distributed.

The published [GoldHEN header](https://github.com/GoldHEN/GoldHEN_Plugins_SDK/blob/bcea3c7ef01dac6d7f9f49ebf9e90fe66d86f5f7/include/GoldHEN.h) defines SDK version `0x100`. The previous [syscall-style wrapper](https://github.com/GoldHEN/GoldHEN_Plugins_SDK/blob/bcea3c7ef01dac6d7f9f49ebf9e90fe66d86f5f7/source/Syscall.c) copied raw RAX into errno and returned -1 on carry. The observed `-1/errno=0x100` is consistent with that exact version marker arriving with carry set. This is an inference from the old wrapper and photo; the new build preserves raw RAX and carry directly to make that response visible.

The version policy is deliberately narrow: **only raw 64-bit value `0x100`** is recognised, whether carry is clear or set. The latter is labelled EXACT 0X100 VIA CARRY. Ordinary errno values, zero, unknown versions, negative replies and unexpected upper bits do not authorise a request. This is not general suppression of errors. The request's own raw value/carry are retained without reinterpreting a failure as success. Actual `/mnt` opens and USB writes/read-back remain the success evidence.

## Install and report

Install **`OpenTS-PS4-0.4.7-usb-raw-reply-test.pkg`**, separate title **`OTPS40015`**, version `00.47`. Use the same attached USB. No game data is needed. Photograph the persistent screen, especially:

- **MNT BEFORE / MNT AFTER** and selected destination.
- **VERSION RAW / CF** and any EXACT 0X100 VIA CARRY label.
- **REQUEST RAW / CF**, or NOT CALLED.
- USB directory/file results and WRITE / READ BACK.

Close using the **PS menu**. A successful USB report goes to **`OpenTS-PS4-USB-TEST.log` in that drive's root**. Internal fallback remains `/data/opents-ps4/user/launch-probe.log` if writable. Logs include both halves of each raw 64-bit reply and the carry flag; the screen shows the low 32 bits of replies.

## Access scope and limits

The scope is the same as [0.4.6](ACCESS-046-RELEASE-NOTES.md): one public GoldHEN current-process access request (command 2) after version query (command 0), only if `/mnt` was inaccessible. If granted, that call changes this process's runtime credentials/filesystem view. The app uses the resulting access only for the documented storage probes and diagnostic reports. It does not install another exploit, patch firmware, update GoldHEN, change persistent settings, mount drives, access other process memory or reformat storage. Backups stay in memory and are not logged. Older builds remain unchanged.

This build has not been physically verified. The user's console has demonstrated direct display, internal logging and a version-query response, but **not successful USB logging, an executed access request, full-engine startup, DS4, audio or campaign play**. A fixed version gate is not a claim that the later request or USB access will succeed.

## Local validation

Tests exercise the exact observed `0x100` plus carry response, normal `0x100`, unavailable/ordinary errors, zero, unsupported versions, unexpected upper bits, denied requests, request success without accessible `/mnt`, and carry-set request replies with separate observed filesystem results. Storage/renderer fixtures still cover destination selection, inaccessible/unwritable roots, read-back and persistent display state.

The same assembly adapter is tested on x86-64 with only the `syscall` instruction replaced by a synthetic kernel-return function. Ten raw-value/carry combinations verify command 500 routing, command/data argument placement and unchanged capture of RAX/CF. This is a simulated response test, not executing a GoldHEN syscall on Linux or physical PS4 testing. Native disassembly is retained. Executable layout and package extraction checks passed, and the host-rendered panel was inspected.

Build with `OO_PS4_TOOLCHAIN` set and `bash scripts/build-raw-probe.sh`. GoldHEN MIT notices/provenance remain retained. Source and artifacts remain private and unpublished. Full engine data locations remain in [the data guide](GAME-DATA.md).
