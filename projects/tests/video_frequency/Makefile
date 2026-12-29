# Runtime diagnostic for the per-project video-frequency policy.
#
#   make                         build AUTO for MSX2
#   make VIDEO_FREQ=50HZ         build forced 50 Hz
#   make VIDEO_FREQ=60HZ         build forced 60 Hz
#   make matrix                  compile all policies and supported VDP targets
#   make run                     run with coherent fMSX flags

NAME         = video_frequency
BUILD        = build/$(MACHINE)_$(VIDEO_FREQ)
SRCS         = diagnostic.c
MODULES      = system bios vdp print input memory
MACHINE      ?= 2
VIDEO_FREQ   ?= AUTO
TARGET       = ROM_32K
CHECKVERSION = 1
ROMSIGN      = 1
APPSIGN      = 1
APPCOMPANY   = GL
APPID        = VF

ALEFC        ?= alefc
ALEFPREFIX   != $(ALEFC) --print-prefix
MSXGL        ?= ../../../build/msxgl
MSXBIN       ?= $(MSXGL)/bin/
include $(MSXGL)/msxgl.mk

.PHONY: matrix
matrix:
	@for machine in 2 2P TR; do \
		for frequency in AUTO 50HZ 60HZ; do \
			$(MAKE) MACHINE=$$machine VIDEO_FREQ=$$frequency all || exit 1; \
		done; \
	done
