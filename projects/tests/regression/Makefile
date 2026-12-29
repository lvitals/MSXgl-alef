# Regression tests of the engine: each line of the screen is a test, OK or
# FAIL with the number of its check, then the total
#
#   make                  the two variants, in build/<variant>
#   make VARIANT=BUFFER all
#                         one variant
#   make VARIANT=BUFFER run
#   make clean
#
# The variants: the options that change the code under test
#   DIRECT      PSG written directly, 32-bit Print_DrawInt
#   BUFFER      PSG through its buffer, 16-bit Print_DrawInt

variants:
	for v in DIRECT BUFFER; do $(MAKE) VARIANT=$$v all || exit 1; done

VARIANT       = DIRECT
NAME          = regression
BUILD         = build/$(VARIANT)
SRCS          = regression.c
MODULES       = system bios vdp print input memory string psg v9990 scroll game/menu \
	device/joymega device/ninjatap vgm/vgm_player vgm/lvgm_player
MACHINE       = 2
TARGET        = ROM_48K
CHECKVERSION  = 1
ROMSIGN       = 1
APPSIGN       = 1
APPCOMPANY    = GL
APPID         = RG
OPTIM         = SIZE

OPTIONS_DIRECT = PSG_ACCESS=PSG_DIRECT PRINT_USE_32B=TRUE
OPTIONS_BUFFER = PSG_ACCESS=PSG_INDIRECT PRINT_USE_32B=FALSE
OPTIONS       = $(OPTIONS_$(VARIANT)) MEM_USE_BUILTIN=FALSE MEM_USE_VALIDATOR=TRUE \
	MEM_USE_FASTSET=TRUE VDP_USE_FASTFILL=TRUE INPUT_KB_UPDATE=TRUE SCROLL_MASK_PATTERN=4 \
	NTAP_DRIVER=NTAP_DRIVER_MSXGL+NTAP_DRIVER_GIGAMIX \
	VGM_USE_MSXMUSIC=FALSE VGM_USE_MSXAUDIO=FALSE VGM_USE_SCC=FALSE \
	LVGM_USE_MSXMUSIC=FALSE LVGM_USE_MSXAUDIO=FALSE LVGM_USE_SCC=FALSE

ALEFC        ?= alefc
MSXGL        ?= ../../../build/msxgl
MSXBIN       ?= $(MSXGL)/bin/
# the options are compiled into the engine too
LIBSRC       ?= ../../../engine/src
include $(MSXGL)/msxgl.mk

.PHONY: variants
