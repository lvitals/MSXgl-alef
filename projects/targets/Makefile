# Targets: the same program (s_target.c) in each program format, each in
# build/<format>
#
#   make                                      every format below
#   make ROM_48K                              one format
#   make TARGET=ROM_ASCII8 ROMSIZE=256 BUILD=build/x all
#                                             one with other options
#   make TARGET=DOS1 RAMADDR=0xC000 BUILD=build/x all
#                                             the variables at 0xC000
#   make clean

# every format, then the mappers in each size and the boot options
targets:
	for t in BIN DOS1 DOS2 ROM_8K ROM_8K_P2 ROM_16K ROM_16K_P2 ROM_32K \
		ROM_48K ROM_48K_ISR ROM_64K ROM_64K_ISR; do \
		$(MAKE) TARGET=$$t all || exit 1; \
	done
	$(MAKE) BIN_USR
	$(MAKE) TARGET=BIN RAMADDR=0xC000 BUILD=build/BIN_RAM all
	$(MAKE) TARGET=DOS1 RAMADDR=0xC000 BUILD=build/DOS1_RAM all
	$(MAKE) TARGET=BIN_USR RAMADDR=0xA000 BUILD=build/BIN_USR_RAM all
	for m in ROM_ASCII8 ROM_KONAMI ROM_KONAMI_SCC; do \
		for s in 64 128 256 512 1024 2048; do \
			$(MAKE) TARGET=$$m ROMSIZE=$$s BUILD=build/$${m}_$${s}K all || exit 1; \
		done; \
	done
	for s in 64 128 256 512 1024 2048 4096; do \
		$(MAKE) TARGET=ROM_ASCII16 ROMSIZE=$$s BUILD=build/ROM_ASCII16_$${s}K all || exit 1; \
	done
	for t in ROM_32K ROM_48K; do \
		$(MAKE) TARGET=$$t DELAYBOOT=1 BUILD=build/$${t}_BDOS all || exit 1; \
		$(MAKE) TARGET=$$t RAMISR=RAMISR_PAGE0 BUILD=build/$${t}_RAMISR all || exit 1; \
	done
	$(MAKE) TARGET=ROM_ASCII8 DELAYBOOT=1 BUILD=build/ROM_ASCII8_BDOS all
	$(MAKE) TARGET=ROM_ASCII8 RAMISR=RAMISR_PAGE0 BUILD=build/ROM_ASCII8_RAMISR all

# one format
FORMATS = BIN DOS1 DOS2 ROM_8K ROM_8K_P2 ROM_16K ROM_16K_P2 ROM_32K ROM_48K ROM_48K_ISR ROM_64K ROM_64K_ISR \
	ROM_ASCII8 ROM_ASCII16 ROM_KONAMI ROM_KONAMI_SCC
$(FORMATS):
	$(MAKE) TARGET=$@ all

# the program with its variables is larger than the RAM from 0xC000 (the
# target's address) up to the disk's work area
BIN_USR:
	$(MAKE) TARGET=$@ CODEADDR=0xB000 all

NAME         = s_target
SRCS         = s_target.c
MODULES      = system bios vdp print input memory
MACHINE      = 1
TARGET       = ROM_32K
CHECKVERSION = 1
ISR          = VBLANK
BANKEDCALL   = 1
DOSARGS      = 1
APPCOMPANY   = GL
APPID        = TA
BUILD        = build/$(TARGET)
# the engine options of this program (the smallest ROM formats): the library
# made from the engine sources with them
OPTIONS      = BIOS_USE_VDP=FALSE BIOS_USE_PSG=FALSE BIOS_USE_SUBROM=FALSE \
	BIOS_USE_DISKROM=FALSE VDP_USE_MODE_G1=FALSE VDP_USE_MODE_G2=FALSE \
	VDP_USE_MODE_MC=FALSE VDP_USE_SPRITE=FALSE VDP_USE_COMMAND=FALSE \
	VDP_USE_UNDOCUMENTED=FALSE VDP_USE_16X16_SPRITE=FALSE \
	INPUT_USE_JOYSTICK=FALSE INPUT_USE_MOUSE=FALSE INPUT_USE_DETECT=FALSE \
	INPUT_USE_ISR_PROTECTION=FALSE INPUT_KB_AS_JOYSTICK=FALSE \
	MEM_USE_DYNAMIC=FALSE DOS_USE_ERROR_HANDLER=FALSE DOS_USE_BIOSCALL=FALSE \
	PRINT_USE_VALIDATOR=FALSE PRINT_USE_32B=FALSE PRINT_COLOR_NUM=1 \
	GAME_USE_STATE=FALSE GAME_USE_VSYNC=FALSE GAME_USE_LOOP=FALSE \
	PAWN_USE_RT_LOAD=TRUE PAWN_USE_SPRT_FX=TRUE ARKOS_BUFFER_ADDR=0xF000 \
	ARKOS_ISR_PROTECTION=FALSE ARKOS_USE_EVENT=FALSE \
	RANDOM_8_METHOD=RANDOM_8_NONE RANDOM_16_METHOD=RANDOM_16_NONE
LIBSRC       = ../../engine/src

# the SDK of this tree (make in MSXgl-alef builds it)
MSXGL        ?= ../../build/msxgl
MSXBIN       ?= ../../build/msxgl/bin/
include $(MSXGL)/msxgl.mk
