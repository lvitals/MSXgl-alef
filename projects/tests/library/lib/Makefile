# A user library: TARGET=LIB makes build/libboxes.a from these sources

NAME          = boxes
SRCS          = boxes.c boxes_asm.asm unused.c
MACHINE       = 1
TARGET        = LIB
LIBFOR        = ROM_32K

ALEFC        ?= alefc
MSXGL        ?= ../../../../build/msxgl
MSXBIN       ?= $(MSXGL)/bin/
include $(MSXGL)/msxgl.mk
