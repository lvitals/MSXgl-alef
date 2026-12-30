# Test of the file functions with MSX-DOS 2 (or Nextor): build/filetest.dsk
# starts it. It fills the disk, then deletes its files.
#
#   make all              the program and its disk, in build
#   make clean

NAME          = filetest
SRCS          = filetest.c
MODULES       = tool/file dos system bios memory
MACHINE       = 1
TARGET        = DOS2
APPID         = FT

ALEFC        ?= alefc
MSXGL        ?= ../../../build/msxgl
MSXBIN       ?= $(MSXGL)/bin/
include $(MSXGL)/msxgl.mk
