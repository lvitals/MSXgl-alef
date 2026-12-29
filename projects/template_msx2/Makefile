# Program template for MSX2: a ROM, built into build/
#
#   make                  build/template.rom
#   make run              run it with matching machine/video timing
#   make clean
#
# A new project starts as a copy of this directory. It builds with the
# MSXgl-alef installed with the alefc in use (make install in MSXgl-alef:
# lib/msxgl beside the alefc's bin, its tools in that bin); MSXGL tells
# another one (make MSXGL=/path, or MSXGL in the environment), ALEFC
# another alefc.

NAME         = template
SRCS         = template.c
MODULES      = system bios vdp print input memory
MACHINE      = 2
VIDEO_FREQ   = AUTO
# AUTO follows the machine/BIOS; use 50HZ or 60HZ to request that VDP cadence.
TARGET       = ROM_32K
CHECKVERSION = 1
ROMSIGN      = 1
APPSIGN      = 1
APPCOMPANY   = GL
APPID        = T2

# engine options of this program, over the ones of MSXgl (its
# config/msxgl_config.h): NAME=value ...
OPTIONS      =

ALEFC        ?= alefc
ALEFPREFIX   != $(ALEFC) --print-prefix
MSXGL        ?= $(ALEFPREFIX)/lib/msxgl
MSXBIN       ?= $(ALEFPREFIX)/bin/
include $(MSXGL)/msxgl.mk
