#!/usr/bin/env bash
set -euo pipefail
project="$(cd -- "$(dirname -- "$0")/.." && pwd)"
if [ -f "$project/.tools/env.sh" ]; then source "$project/.tools/env.sh"; fi
: "${OO_PS4_TOOLCHAIN:?Set OO_PS4_TOOLCHAIN or run setup-sdk.sh}"
export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1
sdk="$OO_PS4_TOOLCHAIN"
cd "$project"
readelf -h -d build/ps4/boot.elf > evidence/elf-inspection.txt
"$sdk/bin/linux/PkgTool.Core" sfo_listentries build/ps4/sce_sys/param.sfo > evidence/sfo-inspection.txt
mkdir -p build/ps4/extracted
"$sdk/bin/linux/PkgTool.Core" pkg_extract build/ps4/IV0000-OTPS40001_00-OPENTSPS4BOOT001.pkg build/ps4/extracted > evidence/pkg-extraction.txt
find build/ps4/extracted -type f >> evidence/pkg-extraction.txt
cmp build/ps4/eboot.bin build/ps4/extracted/uroot/eboot.bin
echo 'PASS packaged eboot matches built eboot' >> evidence/pkg-extraction.txt
sha256sum build/ps4/boot.elf build/ps4/boot.oelf build/ps4/eboot.bin build/ps4/*.pkg > evidence/SHA256SUMS.txt
echo 'PASS ELF/SFO inspection, PKG extraction and eboot comparison'
