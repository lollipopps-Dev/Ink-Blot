# Ink Blot
#   make         build inkblot.nds (needs BlocksDS and python3)
#   make test    build and run the PC tests (needs gcc or clang, and python3)
#   make clean

WONDERFUL_TOOLCHAIN ?= /opt/wonderful
BLOCKSDS            ?= $(WONDERFUL_TOOLCHAIN)/thirdparty/blocksds/core
export WONDERFUL_TOOLCHAIN BLOCKSDS

VERSION := $(shell sed -n 's/^\#define GAME_VERSION "\(.*\)"/\1/p' core/version.h)

ROM   := inkblot.nds
ELF   := build/nds/inkblot.elf
GEN   := build/gen
ICON  := $(GEN)/icon.bmp

CORE_SRC := $(wildcard core/*.c) $(GEN)/font_data.c $(GEN)/scene_data.c
WARN     := -std=gnu11 -Wall -Wextra -Werror

# --- DS build ---

CC9      := $(WONDERFUL_TOOLCHAIN)/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-gcc
ARCH9    := -mthumb -mcpu=arm946e-s+nofp -specs=$(BLOCKSDS)/sys/crts/ds_arm9.specs
CFLAGS9  := $(WARN) $(ARCH9) -O2 -ffunction-sections -fdata-sections \
            -D__NDS__ -D__BLOCKSDS__ -DARM9 \
            -Icore -isystem $(BLOCKSDS)/libs/libnds/include
LDFLAGS9 := $(ARCH9) -L$(BLOCKSDS)/libs/libnds/lib \
            -Wl,--start-group -lnds9 -lc -Wl,--end-group
ARM7ELF  := $(BLOCKSDS)/sys/arm7/main_core/arm7_maxmod.elf
OBJ9     := $(patsubst %.c,build/nds/%.o,$(CORE_SRC) $(wildcard nds/*.c))

.PHONY: all test clean
.DELETE_ON_ERROR:

all: $(ROM)

$(ROM): $(ELF) $(ICON)
	$(BLOCKSDS)/tools/ndstool/ndstool -c $@ -7 $(ARM7ELF) -9 $(ELF) \
		-b $(ICON) "Ink Blot;Version $(VERSION);lollipopps-Dev"

$(ELF): $(OBJ9)
	$(CC9) -o $@ $^ $(LDFLAGS9)

build/nds/%.o: %.c Makefile
	@mkdir -p $(@D)
	$(CC9) $(CFLAGS9) -MMD -MP -c -o $@ $<

# --- Generated files ---

$(GEN)/font_data.c: tools/gen_font.py tools/art.py
	@mkdir -p $(@D)
	python3 $< $@

$(GEN)/scene_data.c: tools/gen_scene.py tools/art.py
	@mkdir -p $(@D)
	python3 $< $@

$(ICON): tools/gen_icon.py
	@mkdir -p $(@D)
	python3 $< $@

# --- PC tests ---

HOSTCC   ?= cc
TEST_OBJ := $(patsubst %.c,build/pc/%.o,$(CORE_SRC) $(wildcard tests/*.c))
SANITIZE := -fsanitize=address,undefined

test: build/pc/run_tests
	./build/pc/run_tests

build/pc/run_tests: $(TEST_OBJ)
	$(HOSTCC) $(SANITIZE) -o $@ $^

build/pc/%.o: %.c Makefile
	@mkdir -p $(@D)
	$(HOSTCC) $(WARN) -g -O1 $(SANITIZE) -Icore -MMD -MP -c -o $@ $<

clean:
	rm -rf build $(ROM)

-include $(OBJ9:.o=.d) $(TEST_OBJ:.o=.d)
