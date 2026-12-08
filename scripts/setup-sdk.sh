#!/usr/bin/env bash
# Ubuntu 24.04 / WSL2. Tools are extracted locally; no system libraries replaced.
set -euo pipefail
project="$(cd -- "$(dirname -- "$0")/.." && pwd)"
tools="$project/.tools"
mkdir -p "$tools/downloads" "$tools/compat"
fetch() {
    local url="$1" dest="$2" sum="$3"
    if [ ! -f "$dest" ]; then curl -fL --retry 3 "$url" -o "$dest"; fi
    printf '%s  %s\n' "$sum" "$dest" | sha256sum -c -
}
fetch https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/download/v0.5.4/toolchain-llvm-18.tar.gz "$tools/downloads/toolchain-llvm-18.tar.gz" 3c7cd5bb593ca74fa1c13fd59f3938dc0fc07985167f7275063019e63abe4526
fetch https://archive.ubuntu.com/ubuntu/pool/main/o/openssl/libssl1.1_1.1.1f-1ubuntu2.24_amd64.deb "$tools/downloads/libssl1.1.deb" 7cf39d70a639017d1dd7c8d36daa2258063608688e449fddf40ffdd46f992a78
tar -xzf "$tools/downloads/toolchain-llvm-18.tar.gz" -C "$tools"
dpkg-deb -x "$tools/downloads/libssl1.1.deb" "$tools/compat"
printf 'export OO_PS4_TOOLCHAIN=%q\nexport LD_LIBRARY_PATH=%q\nexport DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1\n' "$tools/OpenOrbis/PS4Toolchain" "$tools/compat/usr/lib/x86_64-linux-gnu" > "$tools/env.sh"
echo 'SDK ready. Run bash scripts/build-ps4.sh with clang-18, ld.lld-18, make and python3 installed.'
