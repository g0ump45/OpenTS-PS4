# Private launch-isolation candidates 0.4.2

## Hardware report and current limit

The user reports a PS4 Pro on firmware **11.00**, **GoldHEN 2.4b18.9**. Controls Test 0.4 was the first attempted build and failed with CE-34878-0. Both the 0.4.1 Startup Check and USB Logs Test then failed with the same error and no recorded USB logs. A last visible startup stage is not established. There is no successful physical launch or physical verification of these new candidates.

No logs does not prove a failure before main: inaccessible USB/internal paths, a logger failure or an earlier runtime failure can all produce that observation.

## Concrete artifact problem corrected

Our CMake link used the Clang FreeBSD driver. Even with `-nostdlib`, it supplied a conventional interpreter header. The OpenOrbis converter then emitted the SDK interpreter header too. Both delivered 0.4.1 converted executables contain **two `PT_INTERP` headers**.

The SDK SDL sample instead calls `ld.lld` directly. Native CMake targets now pass `--no-dynamic-linker`, leaving the converter to produce one interpreter header. The input ELF must have zero, and the converted OELF exactly one. Packaging additionally checks the entry is inside executable memory, the process parameter exists and PS4 load segments have 16 KiB alignment. Extraction checks still compare the executable and runtime module bytes.

This removes a verified layout anomaly. We cannot establish from host inspection that it caused CE-34878-0 on this console. The earlier extraction and host SDL checks did not validate loader acceptance; that was a gap in the previous verification.

References: [OpenOrbis SDL sample link command](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/blob/master/samples/SDL2/Makefile), [OpenOrbis OELF specification](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/blob/master/docs/MD/OELF%20Specification/PS4%20ELF%20Specification.md). Local before/after layouts are retained in `evidence/launch-041-layout-before.json` and `evidence/launch-042-*-layout.json`.

## Test order

Keep the current firmware and GoldHEN. Insert a writable USB drive before launch. Install these through the existing homebrew package installer; each has a separate title ID and version `00.42`.

1. **`OpenTS-PS4-0.4.2-launch-probe.pkg`**, title **`OTPS40008`**. No game data required. It requests an “executable entry reached” system notification before C runtime initialization, attempts direct-kernel logging, then passes the original argument pointer into the SDK startup routine. From main it requests “main reached” and idles. A black application surface is expected. Close it using the **PS menu**, not an in-app button.
2. If the probe reaches main, try **`OpenTS-PS4-0.4.2-startup-check.pkg`**, title **`OTPS40009`**. No game data required. It displays video, pad and audio stages. Cross toggles a quiet tone after initialization. Options silences it and displays the PS-menu exit instruction. Close from the PS menu.
3. If Startup Check works, try **`OpenTS-PS4-0.4.2-engine-retry.pkg`**, title **`OTPS40010`**. Supply the complete legally obtained game data at **`USB/opents-ps4/data/`** or **`/data/opents-ps4/data/`**. `tibsun.mix`, `local.mix` and the remaining data files must be directly inside that data directory; see [the folder tree](GAME-DATA.md). Saves/settings remain internal at `/data/opents-ps4/user`.

## Reports and interpretation

The launch probe uses **`USB/opents-ps4/logs/launch-probe.log`**, preferring USB0, then USB1, then `/data/opents-ps4/user/launch-probe.log`. It does not use POSIX `stat`, stdio, SDL or the app logger. It uses direct libkernel open/write/fsync calls and never creates a USB mount root.

Its build-local copy of SDK `crt1.o` changes only the `_start` symbol name to `ot_sdk_start`; the process parameters and startup code remain intact. The wrapper is a diagnostic, not a replacement runtime for the engine. Standard SDK libc initialization still runs between the two markers. The probe imports only libkernel and deliberately avoids returning through `_exit`.

| Observation | What it establishes |
| --- | --- |
| `ENTRY_BEFORE_CRT` log or entry notification | Execution reached the diagnostic entry wrapper |
| `CRT_MAIN_REACHED` log or main notification | SDK runtime initialization completed and main ran |
| Entry notification only | Failure may be during filesystem work or SDK runtime initialization; USB absence alone is not a diagnosis |
| Main notification says log unavailable | Launch worked, but every attempted log destination failed |
| No notification or log | Still inconclusive: notifications may be hidden, imports/loader may fail, or the entry wrapper may fail |

Startup Check and Engine Retry continue to append stdout/stderr/stages to **`USB/opents-ps4/logs/opents-ps4.log`**, with internal fallback. Older internal reports are copied when available. No method captures a platform crash dump or guarantees a file if the relevant logger never runs.

After a test, report the notification text, last visible screen stage and any error. If possible, collect the `opents-ps4/logs` folder after closing the app. A log is helpful but is not required to describe the observed result.

## Development scope

Rebuild with `OO_PS4_TOOLCHAIN` set and `bash scripts/build-launch-candidates.sh`. The probe requires `clang-18`, `ld.lld-18` and GNU `objcopy`; engine/startup additionally need CMake. The SDK packager's Linux runtime dependencies must be installed or supplied in `LD_LIBRARY_PATH`. This script uses separate build/package directories and does not overwrite distributed older builds. On this Windows machine, the full engine was built from a hashed source copy on the WSL Linux filesystem to avoid slow shared-drive dependency scans; the exact lab helpers are included in the work bundle.

Local native checks passed for all three candidates: zero input/one converted interpreter, executable entry containment, process-parameter presence, PS4 segment alignment, package extraction comparisons, first logger initializer in engine/startup, direct-kernel-only probe object imports and a byte-for-byte reversible SDK entry-symbol rename. These are structural checks, not execution on a PS4.

These are launch candidates. Host campaign work remains at successful refinery production/placement followed by a barracks-step timeout. Unit production, save/load and completing the first mission remain unverified. This release does not claim they work on PS4. No console settings, firmware or unrelated repositories are changed, and nothing is published publicly.
