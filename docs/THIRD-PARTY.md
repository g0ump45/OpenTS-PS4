# Third-party notices

The boot-test package links SDL2 from OpenOrbis v0.5.4 and OpenOrbis runtime libraries. SDL2 is by Sam Lantinga and contributors, under the zlib license; its unmodified license notice is reproduced in `SDL2-LICENSE.txt`. OpenOrbis is an open source toolchain; its SDK license is reproduced in `OPENORBIS-LICENSE.txt`. Runtime stub modules `libc.prx`, `libSceFios2.prx` and `right.sprx` are copied from the official SDK sample, not from a console or Sony SDK. Review the upstream notices when distributing a later build.

The icon and diagnostic glyphs are original simple geometry authored for this project. No external font or FreeType library is used.

The retained engine snapshot includes miniaudio, LZO, JSON and VQALib sources and their existing notices. Those are not linked into this boot test. The GPL engine license and dependency notices must remain available with any future distribution.

The 0.2 menu package also links the retained OpenTS engine, VQALib, LZO and miniaudio decoding/resampling code. Their original source notices and licenses are retained under `engine/` and the root license. Audio device I/O and networking are disabled in this milestone. The menu screenshots are local validation captures using the user's existing game data; original game archives are not included in the source or release artifacts.

The 0.3 build enables an SDL2 audio device while retaining miniaudio for decode/resampling. The source and dependency notices remain intact. Short captured validation WAVs in the private work bundle contain mixed output from the user's existing game data; they are not original archive distributions or PS4 hardware recordings.

The 0.4 direct controller transport uses the existing OpenOrbis SDK pad and user-service declarations/import libraries. It adds no proprietary SDK or new binary runtime dependency. The host fixtures and local gameplay captures are explicitly labeled as local validation, not PS4 hardware recordings. No original game archives are included.

USB Access Test 0.4.6 uses the MIT-licensed GoldHEN Plugin SDK declarations and an adapted minimal syscall wrapper for its VERSION and current-process JAILBREAK commands. The unmodified header and MIT license are retained in `platform/launch/goldhen/`; the adapter credits GoldHEN, and `evidence/goldhen-sdk-provenance.txt` pins revision `bcea3c7ef01dac6d7f9f49ebf9e90fe66d86f5f7`. No process memory, PRX injection or firmware-offset implementation is used.

Version 0.4.7 retains the same GoldHEN MIT declarations/license. Its adapted indirect syscall assembly captures raw RAX and carry instead of converting through errno. Only the published VERSION and current-process JAILBREAK commands are called; provenance and license remain unchanged.

## First-run setup libraries

See [SETUP-DEPENDENCIES.md](SETUP-DEPENDENCIES.md) for pinned libarchive, XZ/liblzma and zlib source archives, licenses, manifests and native API notes.

The 0.4.9 embedded Mozilla CA bundle is MPL-2.0. Its original bytes, SHA256/count provenance, generator and full license are retained under platform/setup/trust; the license is also included in package notices.


## Public multiplayer TLS (0.5.1)

Mbed TLS 3.6.8, official archive `mbedtls-3.6.8.tar.bz2`, SHA256 `bc54b818e87f49c0b3281dd85d24adaede0e63b4e822e3fbd49c005a38b9595b`. [Upstream release](https://github.com/Mbed-TLS/mbedtls/releases/tag/mbedtls-3.6.8). The unmodified archive is retained at `platform/ps4/vendor/`; PS4 build configuration and socket/RNG callbacks are outside it. The official archive includes its third-party notices and license; see NETWORK-TLS-LICENSE.txt. Runtime trust uses the existing setup Mozilla bundle and its retained notices. No downloaded game assets or profile credentials are distributed.


## Optional PS4 HID API facts (0.5.2)

Keyboard layouts and prototypes use the retained OpenOrbis SDK `orbis/Keyboard.h` and its keyboard sample. Mouse ABI facts (40-byte record, merged open parameter and typed functions) were checked against [shadPS4 mouse.h](https://github.com/shadps4-emu/shadPS4/blob/main/src/core/libraries/mouse/mouse.h). This port uses its own adapter/decoder and does not distribute the emulator. Native HID services are resolved at runtime; hardware execution remains unverified. Touch contacts use the SDK's OrbisPadData fields.
