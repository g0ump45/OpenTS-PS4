# OpenOrbis-only build. Host smoke build is in CMakeLists.txt.
SDK := $(OO_PS4_TOOLCHAIN)
CC := clang
LD := ld.lld
TITLE_ID := OTPS40001
CONTENT_ID := IV0000-OTPS40001_00-OPENTSPS4BOOT001
TITLE := OpenTS-PS4 Boot Test
VERSION := 00.10
SDK_BIN := $(SDK)/bin/linux
# Bundled .NET packager predates Ubuntu 24.04 ICU; metadata uses ASCII only.
export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT := 1
OBJ := build/ps4/logging.o build/ps4/main.o build/ps4/platform.o
CFLAGS := --target=x86_64-pc-freebsd12-elf -std=c11 -O2 -Wall -Wextra -fPIC -funwind-tables -DOPENTS_PS4 -isysroot $(SDK) -isystem $(SDK)/include -I$(SDK)/include/SDL2
LIBS := -lSDL2 -lc -lkernel -lc++ -lSceUserService -lSceVideoOut -lSceAudioOut -lScePad -lSceSysmodule
.PHONY: all elf check-sdk
all: build/ps4/$(CONTENT_ID).pkg
elf: build/ps4/boot.elf
check-sdk:
	@test -f "$(SDK)/lib/libSDL2.a" || (echo 'Set OO_PS4_TOOLCHAIN to the extracted OpenOrbis PS4Toolchain directory'; exit 1)
build/ps4/%.o: src/%.c src/platform.h | check-sdk
	@mkdir -p build/ps4
	$(CC) $(CFLAGS) -c $< -o $@
build/ps4/boot.elf: $(OBJ)
	$(LD) -m elf_x86_64 -pie --script $(SDK)/link.x --eh-frame-hdr -L$(SDK)/lib $(OBJ) $(LIBS) $(SDK)/lib/crt1.o -o $@
build/ps4/eboot.bin: build/ps4/boot.elf
	$(SDK_BIN)/create-fself -in=$< -out=build/ps4/boot.oelf --eboot $@ --paid 0x3800000000000011
build/ps4/sce_sys/param.sfo: Makefile
	@mkdir -p build/ps4/sce_sys/about build/ps4/sce_module
	cp $(SDK)/samples/SDL2/sce_sys/about/right.sprx build/ps4/sce_sys/about/
	cp $(SDK)/samples/SDL2/sce_module/*.prx build/ps4/sce_module/
	python3 scripts/icon.py build/ps4/sce_sys/icon0.png
	$(SDK_BIN)/PkgTool.Core sfo_new $@
	$(SDK_BIN)/PkgTool.Core sfo_setentry $@ APP_TYPE --type Integer --maxsize 4 --value 1
	$(SDK_BIN)/PkgTool.Core sfo_setentry $@ APP_VER --type Utf8 --maxsize 8 --value '$(VERSION)'
	$(SDK_BIN)/PkgTool.Core sfo_setentry $@ ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(SDK_BIN)/PkgTool.Core sfo_setentry $@ CATEGORY --type Utf8 --maxsize 4 --value 'gd'
	$(SDK_BIN)/PkgTool.Core sfo_setentry $@ CONTENT_ID --type Utf8 --maxsize 48 --value '$(CONTENT_ID)'
	$(SDK_BIN)/PkgTool.Core sfo_setentry $@ DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	$(SDK_BIN)/PkgTool.Core sfo_setentry $@ SYSTEM_VER --type Integer --maxsize 4 --value 0
	$(SDK_BIN)/PkgTool.Core sfo_setentry $@ TITLE --type Utf8 --maxsize 128 --value '$(TITLE)'
	$(SDK_BIN)/PkgTool.Core sfo_setentry $@ TITLE_ID --type Utf8 --maxsize 12 --value '$(TITLE_ID)'
	$(SDK_BIN)/PkgTool.Core sfo_setentry $@ VERSION --type Utf8 --maxsize 8 --value '$(VERSION)'
build/ps4/pkg.gp4: build/ps4/eboot.bin build/ps4/sce_sys/param.sfo
	cd build/ps4 && $(SDK_BIN)/create-gp4 -out pkg.gp4 --content-id=$(CONTENT_ID) --files "eboot.bin sce_sys/param.sfo sce_sys/icon0.png sce_sys/about/right.sprx sce_module/libc.prx sce_module/libSceFios2.prx"
build/ps4/$(CONTENT_ID).pkg: build/ps4/pkg.gp4
	cd build/ps4 && $(SDK_BIN)/PkgTool.Core pkg_build pkg.gp4 .
