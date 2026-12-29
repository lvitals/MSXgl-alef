# Test of the 16-bit mappers: the segments above 255, and set_bank
#
#   make                  every mapper, in build/<target>
#   make TARGET=ROM_NEO8 all
#                         one mapper
#   make clean

TARGETS       = ROM_YAMANOOTO ROM_POPOLON ROM_NEO8 ROM_NEO16 ROM_ASCII16X
mappers:
	for t in $(TARGETS); do $(MAKE) TARGET=$$t all || exit 1; done

TARGET        = ROM_NEO8
NAME          = mapper
BUILD         = build/$(TARGET)
SRCS          = mapper.c
MODULES       = system bios vdp print input memory
MACHINE       = 1
ROMSIZE       = 8192
RAWFILES      = 20:low.txt 276:high.txt
BANKEDCALL    = 1
ROMSIGN       = 1
APPID         = MB
OPTIM         = SIZE
# the main program is in 0x4000-0x7FFF: the bank at 0x8000 is the one tested
MAINSEGS_ROM_YAMANOOTO = 2
MAINSEGS_ROM_POPOLON   = 2
MAINSEGS_ROM_NEO8      = 2
MAINSEGS_ROM_NEO16     = 1
MAINSEGS_ROM_ASCII16X  = 1
MAINSEGS      = $(MAINSEGS_$(TARGET))

ALEFC        ?= alefc
MSXGL        ?= ../../../build/msxgl
MSXBIN       ?= $(MSXGL)/bin/
include $(MSXGL)/msxgl.mk

.PHONY: mappers
