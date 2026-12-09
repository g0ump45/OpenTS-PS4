# OpenTS-PS4 0.5.4 — recover the missing desync report

Private diagnostic update. Android source, APKs and releases remain unchanged. This update repairs report collection; the physical Android/PS4 desync is **not yet confirmed resolved**.

## What the supplied console log establishes

The append-only USB log contains three completed attempts that report the mismatch on frame 905, across PS4 0.5.2 and 0.5.3 with different seeds. In 0.5.3, PS4 compares frame 901: local CRC `D2CA1101`, peer CRC `A54A1101`, protocol 13. The remote peer is reported as leaving just before the local mismatch is processed. That sequence alone does not establish which device first diverged or why. The repeatable frame narrows investigation toward the mission opening or related event handling; a missing minimap marker by itself is not a proven cause.

The detailed report was successfully written internally:

`/data/opents-ps4/user/SYNC_H2_1796826320_F905.LOG`

USB export then failed with `filesystem error: in posix_stat ... Function not implemented [/mnt/usb0/opents-ps4]`. The report exporter used libc++ filesystem metadata operations that are unsupported on the console. The main USB logger uses working C file operations, which explains why the ordinary log reached USB while the detailed report did not.

## PS4-only changes

- Desync report export now uses C open/read/write/fstat/mkdir operations, without filesystem status, symlink-status or file-size calls. Source files and destination files are opened without following symlinks. Incomplete USB copies are removed; internal originals are retained.
- On launch, after the user directory is configured, PS4 attempts to recover the three newest retained `SYNC_H…LOG` reports. This includes the report from the already-failed match; no replay is required just to retrieve it.
- Validated report contents are also appended to `opents-ps4.log` between `PS4_DESYNC_REPORT_CONTENT_BEGIN` and `PS4_DESYNC_REPORT_CONTENT_END`. Main-log embedding is capped at 2 MiB per report; a separate USB copy may be up to 64 MiB. If USB export fails, the embedded content still provides a fallback when the internal report can be opened.
- Added PS4-only cumulative checksum-stage and scripted-action logging around frames 880–920, the observed failure window. These diagnostics copy existing values and do not draw additional random numbers, alter checksums, suppress desync checks or change network packets.

The previous math/protocol compatibility candidates remain present. The new evidence shows they did not resolve the reported physical failure; they are not described as a confirmed fix.

## Test and installation

A regression fixture reproduces the libc++ ENOSYS failure, then checks the replacement USB export, recovery of an existing report, main-log fallback, preservation of the original, and rejection of private filenames and source symlinks. Native and hosted build results and recovery checks are retained under `evidence/desync-054-*` and `evidence/engine-054-*`. The final hosted app also recovered a retained report through its actual startup path before displaying the menu. Two final hosted engines reached frame 960 with all 46 shared state samples matching; the 45 samples before their scheduled shutdown also match the preserved 0.5.3 run through frame 928. The shutdown frame is not used for comparison with the longer 0.5.3 run. Host tests are not console acceptance.

Install `OpenTS-PS4-0.5.4-recovery-test.pkg` with GoldHEN's Package Installer. It keeps title ID `OTPS40024` and uses app version `00.58`. Allow replacement of the prior test app; keep existing game data and saves. The installed name and original Tiberian Sun cover icon are retained. No Android update or firmware change is required.

**For the next test, just keep the USB inserted and open the app until its menu appears, then close it using the PS menu.** Send the updated `USB:/opents-ps4/logs/opents-ps4.log` and any files now present in `USB:/opents-ps4/exports/desync/`. The startup recovery should collect the existing report before another multiplayer session is needed.

If another match is played, also retain Android's existing desync report if available; do not change its version or files to obtain it. Use the same compatibility mode and matching data as before. Game data remains at `/data/opents-ps4/data` or `USB:/opents-ps4/data`.
