# Test of the JSX and JSX-C controllers. The device is simulated by jsx.tcl:
#
#   openmsx -machine C-BIOS_MSX2 -cart build/jsx.rom -script jsx.tcl
#
# Without it, the tests show SKIP.
#
#   make all              the program, in build
#   make clean

NAME          = jsx
SRCS          = jsx.c
MODULES       = device/jsx system bios vdp print input memory
MACHINE       = 1
TARGET        = ROM_32K
CHECKVERSION  = 1
ROMSIGN       = 1
APPSIGN       = 1
APPCOMPANY    = GL
APPID         = JX

ALEFC        ?= alefc
MSXGL        ?= ../../../build/msxgl
MSXBIN       ?= $(MSXGL)/bin/
include $(MSXGL)/msxgl.mk
