# Build on Windows / WSL2

The PS4 build was made in Windows-hosted WSL2 **Ubuntu-24.04**, using `clang-18`, `ld.lld-18`, `make`, Python 3 and the official OpenOrbis **v0.5.4 / LLVM 18** release. Windows `gh` was signed out; the existing Git credential manager supplied the authorized GitHub sign-in. The SDK is separate from all existing game builds.

## Reproduce

In Ubuntu 24.04 / WSL2, install compiler utilities if absent:

```sh
sudo apt-get update
sudo apt-get install clang-18 lld-18 make python3 curl ca-certificates
cd /path/to/OpenTS-PS4
bash scripts/setup-sdk.sh
bash scripts/build-ps4.sh
```

The setup script pins and checks the SDK archive SHA256 and locally extracts Ubuntu's OpenSSL 1.1 compatibility package. The hashes record the downloaded bytes used here; they are not upstream signatures. OpenSSL 1.1 is used only by the legacy build-time packager, never linked into the boot test. No system OpenSSL is replaced. SDK/runtime downloads remain under ignored `.tools/`.

OpenOrbis's bundled .NET packager initially failed on Ubuntu 24.04 because of ICU and OpenSSL runtime compatibility. `DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1` and the local compatibility library resolved both failures. No console firmware operation was involved.

Alternatively set `OO_PS4_TOOLCHAIN` and the packager's `LD_LIBRARY_PATH` yourself, then run `scripts/build-ps4.sh`. The wrapper handles spaces in Windows workspace paths using temporary symbolic links. `make elf` builds only the ELF; `make` also creates eboot, SFO, GP4 and PKG. Direct make use requires an SDK path without spaces. Compiler overrides: `PS4_CC` and `PS4_LD`.

Outputs:

```text
build/ps4/boot.elf
build/ps4/boot.oelf
build/ps4/eboot.bin
build/ps4/IV0000-OTPS40001_00-OPENTSPS4BOOT001.pkg
```

Package identity is `OTPS40001`, app version `00.10`. It is a development identifier, not an officially allocated PlayStation title. `SYSTEM_VER=0` is package metadata and does not prove compatibility with any firmware.

## Host checks

On Linux with SDL2 development files and CMake:

```sh
cmake -S . -B build/host-cmake
cmake --build build/host-cmake
ctest --test-dir build/host-cmake --output-on-failure
SDL_VIDEODRIVER=dummy build/host-cmake/opents-ps4-boot --frames 5
```

`tests/virtual_input.c` requires host SDL >=2.0.14. Compile `src/main.c` separately with `-Dmain=ot_boot_main`, then link it with that test, `src/platform.c` and SDL2. The project-specific host script used here is retained as `scripts/host-lab.sh`; it uses existing `/opt/opents-tools` in WSL `OpenTS-Display-Build`. It creates clearly labeled fixture files, tests synthetic input, and saves a BMP. These are Linux tests, not native PS4 execution.

The engine snapshot is not connected to these builds. Its existing CMake rejects non-Linux PortMaster targets. Do not rename Linux binaries or packages to imply a PS4 game build.

## Engine menu build

The separate full engine target and package are built with `bash scripts/build-menu.sh`. See [engine integration](ENGINE-INTEGRATION.md) for dependencies, outputs and console paths. The commands above remain the original 0.1 diagnostic build.

## Historical 0.3 play-test build

Use `bash scripts/build-playtest.sh` for the 0.3 package layout. Older release source archives retain their original scripts. See [the current guide](PLAYTEST.md).

## Current 0.4 controls build

Use `bash scripts/build-controls.sh` for the direct Orbis DS4 controller build. `build-menu.sh` now forwards to it. The native target still uses the internal name `opents-ps4-menu`; the package is written separately under `build/controls-package/`, title ID `OTPS40004`, app version `00.40`. Earlier release source archives and delivered builds are unchanged.

Local lab checks use `scripts/test-pad-host-lab.sh` and `scripts/test-controls-host-lab.sh campaign` / `skirmish` in the existing WSL validation environment. These scripts require the retained `/opt/opents-tools` host dependencies and complete local game data. Raw decoding and native OS-call mocking are separate checks; neither is physical controller testing. Host-only replay, screenshots and automated exits are excluded from native builds. See [the controls guide](DUALSHOCK4.md).

The 0.4 lab performed clean Linux-local source builds for both targets because the rectangle layout changed. `scripts/build-controls-clean-lab.sh host` / `native` retains the project-specific workflow; the copied engine/platform/source files are SHA256-checked against `evidence/controls-build-source-manifest.json`. Do not mix old objects with the corrected `rect.h`. Standard `build-controls.sh` uses CMake dependency tracking; start with a fresh build directory when rebuilding across these milestones. `scripts/test-geometry-host-lab.sh` checks the geometry layout, corners and tactical coordinate round trip.
