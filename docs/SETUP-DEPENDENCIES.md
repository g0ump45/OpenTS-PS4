# Game files setup dependencies

The first-run screen and native setup backend are project code under GPL-3.0-or-later. File filtering and extraction manifests follow the existing Android installer and OpenTS-RISCV-parity installer. The source JSON is retained beside generated manifest.inc. No original game assets are bundled in this repository or PKG.

Bundled source archives in platform/setup/vendor are pinned by SHA256 in CMakeLists.txt and unpacked locally during configuration, without network access:

- libarchive 3.8.11: https://www.libarchive.org/ — BSD licenses; full COPYING and per-source notices are inside the retained upstream source archive. Used for ZIP and RAR reads.
- XZ Utils 5.8.2 / liblzma: https://tukaani.org/xz/ — 0BSD for liblzma; full COPYING and source notices are retained in the archive. Used for pinned installer LZMA streams.
- zlib 1.3.1: https://zlib.net/ — zlib license, retained in README and source notices inside the archive. Used for deflate and CRC32.

Only archive reads and direct file copies are exposed by setup. Executable installers are decoded as data using pinned offsets; they are never run. LANGUAGE.DLL is parsed as string-resource data by the Android reader; it is never loaded as native code. Settings, saves and executables are excluded from imports.

Native HTTPS uses the OpenOrbis declarations for SceNet, SceSsl and SceHttp. TLS verification is not disabled. HTTPS redirects are followed explicitly, partial transfers are retained and resumed, and every completed package must match its pinned length and SHA256 before extraction. The Spanish MediaFire link is resolved from the original Android manifest page and restricted to its expected HTTPS download host.

Archive-library configuration and runtime networking are new native paths and need console validation. No PS4 runtime success is inferred from host tests.

## Native HTTPS trust in 0.4.9

The user's 0.4.8 console log reports send result `0x8095F00C` (unknown CA): https://www.psdevwiki.com/ps4/Template%3ACE . The app now loads the retained Mozilla/curl root bundle before creating any request, using the SDK `SslPem` pointer-array ABI, complete CRLF PEM records including a NUL byte, and storage retained for the HTTP context's lifetime. It enables server, hostname, validity-date and known-CA checks plus SNI, and never uses a certificate-verification bypass. Connections request keepalive and remain owned/closed per hop.

Certificate source: https://curl.se/ca/cacert.pem , retained exactly in `platform/setup/trust/cacert.pem`; retrieval date, SHA256 and count are in `trust/provenance.json`. The generated `bundle.inc` is reproduced by `scripts/generate-setup-trust.py`. The 113-certificate bundle is Mozilla data under MPL-2.0; the full license is retained in `trust/LICENSE.txt` and package notices. Certificates are updated with the app, never downloaded or trusted dynamically by the PS4.

Native ABI/PEM/keepalive research references (no implementation code copied):
- https://github.com/Xyhlo/SSPI/blob/dc6cb98ee0b1c68d67bfee581fcbcb241246f456/app/NativeHttp.cs
- https://github.com/e1z0/PS4-Games-Installer/blob/main/DEVELOPMENT.md
- https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/blob/master/include/orbis/Ssl.h

Host API fixtures check CA lifetime/size/CRLF, verified flags, keepalive, redirects/resume/errors and visible-buffer ownership. They model API contracts, not PS4 TLS cryptography or physical scanout. Actual freeware downloads use desktop HTTPS; the production native transfer code is tested against the fixture with those same real installer bytes, then the installed data is loaded by the host engine. Console TLS and flicker acceptance still require the user's test.
