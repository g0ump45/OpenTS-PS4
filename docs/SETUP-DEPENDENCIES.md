# Game files setup dependencies

The first-run screen and native setup backend are project code under GPL-3.0-or-later. File filtering and extraction manifests follow the existing Android installer and OpenTS-RISCV-parity installer. The source JSON is retained beside generated manifest.inc. No original game assets are bundled in this repository or PKG.

Bundled source archives in platform/setup/vendor are pinned by SHA256 in CMakeLists.txt and unpacked locally during configuration, without network access:

- libarchive 3.8.11: https://www.libarchive.org/ — BSD licenses; full COPYING and per-source notices are inside the retained upstream source archive. Used for ZIP and RAR reads.
- XZ Utils 5.8.2 / liblzma: https://tukaani.org/xz/ — 0BSD for liblzma; full COPYING and source notices are retained in the archive. Used for pinned installer LZMA streams.
- zlib 1.3.1: https://zlib.net/ — zlib license, retained in README and source notices inside the archive. Used for deflate and CRC32.

Only archive reads and direct file copies are exposed by setup. Executable installers are decoded as data using pinned offsets; they are never run. LANGUAGE.DLL is parsed as string-resource data by the Android reader; it is never loaded as native code. Settings, saves and executables are excluded from imports.

Native HTTPS uses the OpenOrbis declarations for SceNet, SceSsl and SceHttp. TLS verification is not disabled. HTTPS redirects are followed explicitly, partial transfers are retained and resumed, and every completed package must match its pinned length and SHA256 before extraction. The Spanish MediaFire link is resolved from the original Android manifest page and restricted to its expected HTTPS download host.

Archive-library configuration and runtime networking are new native paths and need console validation. No PS4 runtime success is inferred from host tests.
