# Tests of the features added after MSXgl 1.5.3: each line of the screen is a
# test, OK or FAIL with the number of its check, then the total
#
#   make                  the two variants, in build/<variant>
#   make VARIANT=BUFFER all
#                         one variant
#   make VARIANT=BUFFER run
#   make clean
#
# The variants: the options that change the code under test
#   DIRECT      PSG written directly, 16-bit coordinates
#   BUFFER      PSG through its buffer, 8-bit coordinates

variants:
	for v in DIRECT BUFFER; do $(MAKE) VARIANT=$$v all || exit 1; done

VARIANT       = DIRECT
NAME          = features
BUILD         = build/$(VARIANT)
SRCS          = features.c
MODULES       = system bios vdp print input memory math psg game/pawn
MACHINE       = 2
TARGET        = ROM_48K
CHECKVERSION  = 1
ROMSIGN       = 1
APPSIGN       = 1
APPCOMPANY    = GL
APPID         = FT
OPTIM         = SIZE

OPTIONS_DIRECT = PSG_ACCESS=PSG_DIRECT VDP_UNIT=VDP_UNIT_U16
OPTIONS_BUFFER = PSG_ACCESS=PSG_INDIRECT VDP_UNIT=VDP_UNIT_U8
OPTIONS       = $(OPTIONS_$(VARIANT)) PSG_USE_NOTES=TRUE \
	PRINT_USE_FRAME=TRUE PRINT_USE_DRAW_STYLE=TRUE \
	PAWN_USE_DEFAULT_ACTION=TRUE PAWN_USE_PHYSICS=FALSE

ALEFC        ?= alefc
MSXGL        ?= ../../../build/msxgl
MSXBIN       ?= $(MSXGL)/bin/
# the options are compiled into the engine too
LIBSRC       ?= ../../../engine/src
include $(MSXGL)/msxgl.mk

.PHONY: variants
