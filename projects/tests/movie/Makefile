# Tests of the MGV video player and of the MGC cinematic player: each line of
# the screen is a test, OK or FAIL with the number of its check, then the total
#
#   make                  the two variants, in build/<variant>
#   make VARIANT=DOUBLE all
#                         one variant
#   make VARIANT=DOUBLE run
#   make clean
#
# The variants: the buffers of the video player
#   SINGLE      the engine library
#   DOUBLE      MGV_USE_DOUBLE_BUFFER=TRUE

variants:
	for v in SINGLE DOUBLE; do $(MAKE) VARIANT=$$v all || exit 1; done

VARIANT       = SINGLE
NAME          = movie
BUILD         = build/$(VARIANT)
SRCS          = movie.c
MODULES       = system bios vdp print input memory localize compress/pletter \
	mgv/mgv_player mgc/mgc_player
MACHINE       = 2
TARGET        = ROM_32K
CHECKVERSION  = 1
ROMSIGN       = 1
APPSIGN       = 1
APPCOMPANY    = GL
APPID         = MV
OPTIM         = SIZE

ALEFC        ?= alefc
MSXGL        ?= ../../../build/msxgl
MSXBIN       ?= $(MSXGL)/bin/
ifeq ($(VARIANT),DOUBLE)
# the option is compiled into the engine too
OPTIONS       = MGV_USE_DOUBLE_BUFFER=TRUE
LIBSRC       ?= ../../../engine/src
endif
include $(MSXGL)/msxgl.mk

.PHONY: variants
