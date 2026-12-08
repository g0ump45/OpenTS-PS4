# Initial 0.1 dependency audit — 8 December 2026

Historical findings below describe the initial boot-test audit. The 0.2 engine target now compiles and links successfully; POSIX declaration, source-location, range-header and INI lookup blockers are resolved. See [engine integration](ENGINE-INTEGRATION.md) and [menu verification](MENU-TEST-RESULTS.md) for current status. Audio and networking remain disabled for the menu milestone.

The imported PortMaster tree is the latest local `fixes-20261208/arm64` development snapshot. It uses C++20, SDL2 software presentation, miniaudio, LZO, VQALib, POSIX threading and OpenSSL relay networking. The boot test uses C11 and SDL2 only, with OpenOrbis platform imports. `evidence/engine-audit.txt` contains representative SDK syntax-probe failures, not an exhaustive engine build.

| Component | Finding against OpenOrbis v0.5.4 | Next integration work |
|---|---|---|
| CPU / ABI | LLVM 18 produces x86-64 ELF, OELF and SELF/eboot successfully | Audit pointer-width assumptions in engine serialization, platform shims and assembly; do not assume CPU match proves ABI compatibility |
| C++20 / libc++ | SDK headers lack `<ranges>` used by `engine/code/vector.h`; probes also hit `abs`, `nanosleep`, `locale_t`, `usleep`, `fileno` incompatibilities | Create PS4 compatibility layer and choose a supported C++ library/feature strategy before engine build |
| Build configuration | `OPENTS_PORTMASTER` requires `CMAKE_SYSTEM_NAME=Linux`; otherwise original tree takes Android/Windows branches | Add a distinct PS4 engine target; avoid pretending Orbis is Linux |
| SDL2 graphics | SDK headers report SDL 2.0.9; official sample uses window surface + software renderer | Boot test compiled and packaged with this path; verify PS4 presentation. Imported video code has streaming/presentation textures and cursor composition needing separate runtime checks |
| DS4 input | SDL native PS4 joystick backend and ScePad library included; VID/PID, GUID, name, raw buttons/axes logged | Verify synthetic IDs, mappings and reconnect on console; touchpad mapping remains unimplemented |
| Display scaling | New platform helper aspect-fits any positive output size with 64-bit products | 1080p/4K/4:3 calculations pass locally; SDL-reported mode is not proof of actual HDMI negotiation or 4K support |
| Audio / miniaudio | Engine `audiodevice_ma.cpp` probe fails in SDK C++ threading headers. Existing device backend does not provide a reviewed PS4 SceAudioOut path | Retain decode/mixer logic after porting headers; implement SDL audio or SceAudioOut device adapter. Boot test deliberately emits no audio |
| LZO | All three vendored C sources cross-compiled successfully; not needed by boot test | Link and run save/map codec tests before engine use |
| VQALib / video playback | Existing `code/vqalib` decoder retained; Windows/Android/PortMaster surfaces are platform-specific | Cross-compile and verify decoded frame formats, timing, movie audio and presentation |
| Startup / crashes | Linux startup uses `pthread_getattr_np`, `dladdr`, Linux `ucontext` register layout and signals | Replace with PS4 startup/logging and a separate crash reporting strategy |
| Files / saves | Engine uses `std::filesystem` and Android/Linux compatibility branches; `/app0` cannot serve as writable user storage | Boot probe uses C directory/stat APIs. Later direct engine user data to tested writable paths; implement saves explicitly |
| Networking / TLS | Current relay requires OpenSSL, CA files, DNS, sockets, poll and std::thread; no PS4 OpenSSL dependency bundled | Keep networking out of initial boot. Port platform network initialization and TLS/certificate verification; never disable certificate checks |
| bgfx / GLES / EGL | PortMaster branch excludes bgfx; original non-PortMaster branches expect other platforms | Use existing software frame rendering initially; do not bring Android EGL/GLES into PS4 boot |
| Packaging | SDK create-fself, create-gp4 and PkgTool work with documented host runtime compatibility settings | Firmware/homebrew installation must be tested physically |

Priorities after the boot test: obtain console logs; resolve C++20/runtime blockers; add a real PS4 engine build target; port frame/input adapters; add an audio device; validate data loading and a menu before campaigns or multiplayer.

References: [official OpenOrbis toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain), [release used](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/tag/v0.5.4), [official SDL sample Makefile](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/blob/master/samples/SDL2/Makefile), [official SDL sample startup](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/blob/master/samples/SDL2/SDL2/main.cpp). No official Sony SDK is used.
