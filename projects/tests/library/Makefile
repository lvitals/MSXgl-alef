# Test of a user library (lib/, TARGET=LIB) linked by a program (ADDLIBS)
#
#   make all              the library, then the program, in build
#   make run
#   make clean

NAME          = library
SRCS          = library.c
MODULES       = system bios vdp print input memory
ADDLIBS       = lib/build/libboxes.a
MACHINE       = 1
TARGET        = ROM_32K
CHECKVERSION  = 1
ROMSIGN       = 1
APPSIGN       = 1
APPCOMPANY    = GL
APPID         = LB

ALEFC        ?= alefc
MSXGL        ?= ../../../build/msxgl
MSXBIN       ?= $(MSXGL)/bin/
include $(MSXGL)/msxgl.mk

# the library has its own Makefile
$(ADDLIBS): $(wildcard lib/*.[ch] lib/*.asm lib/Makefile)
	cd lib && $(MAKE) ALEFC=$(ALEFC) MSXGL=$(abspath $(MSXGL)) MSXBIN=$(abspath $(MSXBIN))/ all
