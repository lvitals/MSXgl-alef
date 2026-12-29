# Tests of the devices, with their signals simulated (the V9990 is a real or an
# emulated one, or its test is skipped): each line of the screen
# is a test, OK or FAIL with the number of its check, then the total
#
#   make all              the program, in build
#   make run
#   make clean

NAME          = device
SRCS          = device.c
MODULES       = system bios vdp print input memory v9990
MACHINE       = 1
TARGET        = ROM_32K
CHECKVERSION  = 1
ROMSIGN       = 1
APPSIGN       = 1
APPCOMPANY    = GL
APPID         = DV
OPTIM         = SIZE

ALEFC        ?= alefc
MSXGL        ?= ../../../build/msxgl
MSXBIN       ?= $(MSXGL)/bin/
include $(MSXGL)/msxgl.mk
