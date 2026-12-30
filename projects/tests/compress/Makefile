# Tests of the unpackers, to RAM and to VRAM: each line of the screen is a
# test, OK or FAIL with the number of its check, then the total
#
#   make                  all the variants, in build/<variant>
#   make VARIANT=PLE_2 all
#                         one variant
#   make VARIANT=PLE_2 run
#   make clean
#
# The variants: the formats, and the machine
#   PLE_1, PLE_2    Pletter
#   BIT_1, BIT_2    Bitbuster, Bitbuster 2
#   LZ_1, LZ_2      LZ48, ZX0
#   RLE_1, RLE_2    RLE0, RLE4, RLE8, RLEp
#   BITS_1, BITS_2  RLEb
#   MASK_1, MASK_2  the same with the mask chunks of RLEp, the interrupts
#                   disabled during the whole function
#   ZPLE_1, ZPLE_2, ZBIT_1, ZBIT_2, ZLZ_1, ZLZ_2
#                   PLE, BIT and LZ with the data packed by msxzip (the others
#                   have the ones of the packers of their authors)
#   1: 16 KB of VRAM, on MSX1    2: 128 KB, on MSX2

VARIANTS = PLE_1 PLE_2 BIT_1 BIT_2 LZ_1 LZ_2 RLE_1 RLE_2 BITS_1 BITS_2 MASK_1 MASK_2 \
	ZPLE_1 ZPLE_2 ZBIT_1 ZBIT_2 ZLZ_1 ZLZ_2

variants:
	for v in $(VARIANTS); do $(MAKE) VARIANT=$$v all || exit 1; done

VARIANT       = PLE_2
PACKED       := $(firstword $(subst _, ,$(VARIANT)))
FORMATS      := $(PACKED:Z%=%)
NAME          = compress
BUILD         = build/$(VARIANT)
SRCS          = compress.c
MODULES_PLE   = compress/pletter
MODULES_BIT   = compress/bitbuster compress/bitbuster2
MODULES_LZ    = compress/lz48 compress/zx0
MODULES_RLE   = compress compress/rle0 compress/rle4 compress/rle8
MODULES_BITS  = compress/rleb
MODULES_MASK  = $(MODULES_RLE)
MODULES       = system bios vdp print input memory $(MODULES_$(FORMATS))
MACHINE      := $(lastword $(subst _, ,$(VARIANT)))
TARGET        = ROM_48K
CHECKVERSION  = 1
ROMSIGN       = 1
APPSIGN       = 1
APPCOMPANY    = GL
APPID         = CP
OPTIM         = SIZE

OPTIONS_PLE   = TEST_PLE=TRUE
OPTIONS_BIT   = TEST_BIT=TRUE
OPTIONS_LZ    = TEST_LZ=TRUE
OPTIONS_RLE   = DATA_DIR=$(BUILD)
OPTIONS_BITS  = TEST_BITS=TRUE DATA_DIR=$(BUILD)
OPTIONS_MASK  = DATA_DIR=$(BUILD) COMPRESS_USE_RLEP_MASK=TRUE COMPRESS_DI_MODE=COMPRESS_DI_FULL
OPTIONS_1     = COMPRESS_VRAM_ADDR=VDP_VRAM_ADDR_14
OPTIONS_2     = COMPRESS_VRAM_ADDR=VDP_VRAM_ADDR_17
OPTIONS       = $(OPTIONS_$(FORMATS)) $(OPTIONS_$(MACHINE))
ifneq ($(FORMATS),$(PACKED))
OPTIONS      += TEST_MSXZIP=TRUE DATA_DIR=$(BUILD)
endif

ALEFC        ?= alefc
MSXGL        ?= ../../../build/msxgl
MSXBIN       ?= $(MSXGL)/bin/
# the options are compiled into the engine too
LIBSRC       ?= ../../../engine/src
include $(MSXGL)/msxgl.mk

# the packed data
MASK_RLE  =
MASK_MASK = -mask
DATA = $(BUILD)/runs.rl0 $(BUILD)/runs.rl4 $(BUILD)/runs.rl8 $(BUILD)/runs.rlep
ifneq ($(filter RLE MASK,$(FORMATS)),)
$(PROG): $(DATA)
endif
$(DATA): runs.bin Makefile
	$(MSXBIN)msxtool mkdir $(BUILD)
	$(MSXBIN)msxzip -rle0 runs.bin -o $(BUILD)/runs.rl0
	$(MSXBIN)msxzip -rle4 runs.bin -o $(BUILD)/runs.rl4
	$(MSXBIN)msxzip -rle8 runs.bin -o $(BUILD)/runs.rl8
	$(MSXBIN)msxzip -rlep -def auto $(MASK_$(FORMATS)) runs.bin -o $(BUILD)/runs.rlep

ifeq ($(FORMATS),BITS)
$(PROG): $(BUILD)/runs.rlb
endif
$(BUILD)/runs.rlb: runs.bin Makefile
	$(MSXBIN)msxtool mkdir $(BUILD)
	$(MSXBIN)msxzip -rleb runs.bin -o $@

ZIP_PLE     = $(BUILD)/data.pletter
ZIP_BIT     = $(BUILD)/data.bitbuster $(BUILD)/data.bitbuster2
ZIP_LZ      = $(BUILD)/data.lz48 $(BUILD)/data.zx0
ifneq ($(FORMATS),$(PACKED))
$(PROG): $(ZIP_$(FORMATS))
endif
$(BUILD)/data.%: ../../samples/content/zip/data10.bin Makefile $(wildcard $(MSXBIN)msxzip)
	$(MSXBIN)msxtool mkdir $(BUILD)
	$(MSXBIN)msxzip -$* $< -o $@

.PHONY: variants
