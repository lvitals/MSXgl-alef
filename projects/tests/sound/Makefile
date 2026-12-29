# Tests of the sound chips and of the VGM/lVGM players: each line of the
# screen is a test, OK, FAIL with the number of its check, or SKIP when the
# chip is not there, then the total
#
#   make                  all the variants, in build/<variant>
#   make VARIANT=CHIPS all
#                         one variant
#   make VARIANT=CHIPS run
#   make clean
#
# The variants: the options that change the code under test
#   DIRECT      internal and external PSG, written directly
#   BUFFER      internal and external PSG, through their buffers
#   FIVE        the five PSG (internal, external, Darky, OPNA), written directly
#   FIVEBUF     the five PSG, through their buffers
#   CHIPS       SCC, MSX-Music, MSX-Audio, OPL4 and OPNA
#   VGM         the players, with the data of every chip

VARIANTS      = DIRECT BUFFER FIVE FIVEBUF CHIPS VGM

variants:
	for v in $(VARIANTS); do $(MAKE) VARIANT=$$v all || exit 1; done

VARIANT       = DIRECT
NAME          = sound
BUILD         = build/$(VARIANT)
MACHINE       = 1
TARGET        = ROM_48K
CHECKVERSION  = 1
ROMSIGN       = 1
APPSIGN       = 1
APPCOMPANY    = GL
APPID         = SO
OPTIM         = SIZE

BASE          = system bios vdp print input memory psg
SRCS_PSG      = sound_psg.c
SRCS_CHIPS    = sound_chips.c
SRCS_VGM      = sound_vgm.c
KIND_DIRECT   = PSG
KIND_BUFFER   = PSG
KIND_FIVE     = PSG
KIND_FIVEBUF  = PSG
KIND_CHIPS    = CHIPS
KIND_VGM      = VGM
KIND          = $(KIND_$(VARIANT))
SRCS          = $(SRCS_$(KIND))
MODULES_PSG   =
MODULES_CHIPS = scc msx-music msx-audio audio/opl4 audio/opna
MODULES_VGM   = $(MODULES_CHIPS) vgm/vgm_player vgm/lvgm_player
MODULES       = $(BASE) $(MODULES_$(KIND))

FIVE_PSG      = PSG_INTERNAL+PSG_EXTERNAL+PSG_DARKY+PSG_OPNA
OPTIONS_DIRECT  = PSG_CHIP=PSG_BOTH PSG_ACCESS=PSG_DIRECT
OPTIONS_BUFFER  = PSG_CHIP=PSG_BOTH PSG_ACCESS=PSG_INDIRECT
OPTIONS_FIVE    = PSG_CHIP=$(FIVE_PSG) PSG_ACCESS=PSG_DIRECT
OPTIONS_FIVEBUF = PSG_CHIP=$(FIVE_PSG) PSG_ACCESS=PSG_INDIRECT
OPTIONS_CHIPS   = SCC_USE_CHANNEL=TRUE MSXMUSIC_USE_CHANNEL=TRUE \
	MSXAUDIO_USE_CHANNEL=TRUE MSXAUDIO_USE_ADPCM=TRUE \
	OPL4_USE_CHANNEL=TRUE OPNA_USE_CHANNEL=TRUE
OPTIONS_VGM     = PSG_CHIP=PSG_BOTH PSG_ACCESS=PSG_INDIRECT \
	MSXAUDIO_USE_ADPCM=TRUE VGM_USE_OPL4=TRUE VGM_USE_OPNA=TRUE \
	LVGM_USE_PSG2=TRUE LVGM_USE_OPL4=TRUE LVGM_USE_OPNA=TRUE
OPTIONS       = $(OPTIONS_$(VARIANT)) PSG_USE_DETECTION=TRUE PSG_USE_CHANNEL=TRUE \
	PSG_USE_EXTRA=TRUE PSG_USE_RESUME=TRUE

ALEFC        ?= alefc
MSXGL        ?= ../../../build/msxgl
MSXBIN       ?= $(MSXGL)/bin/
# the options are compiled into the engine too
LIBSRC       ?= ../../../engine/src
include $(MSXGL)/msxgl.mk

.PHONY: variants
