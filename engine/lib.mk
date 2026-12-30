# The engine libraries of one machine, every program class:
#
#   make -f engine/lib.mk MACHINE=2 OUT=dir OBJ=dir MSXTOOL=path
#
# OUT gets
#   libmsxgl.a                 the modules that are the same in every program
#                              class and have no other module with their
#                              functions (always linked)
#   libmsxgl-<class>.a         the modules that change with the program class
#                              (CLASSMODULES): the one of the program's class
#   libmsxgl-<module>.a        a module of OWNMODULES: linked when the
#                              program's MODULES name it
#   libmsxgl-<module>-sign.a   a module of SIGNMODULES built for the
#                              application signature: linked instead when
#                              the program has one
# built from engine/src with engine/config/msxgl_config.h (the options of
# every machine). No symbol is in two of the libraries a program links. They
# are made again when a file of engine/src, engine/content or engine/config
# is newer than OUT/libmsxgl.a.

ALEFC   = alefc
MSXTOOL = msxtool
SRC     = engine/src
CONTENT = engine/content
CONFIG  = engine/config

# the program classes (programs with the same engine code) and a TARGET of
# each
CLASSES       = rom romisr bin dos0 dos1 dos2
TARGET_rom    = ROM_32K
TARGET_romisr = ROM_48K_ISR
TARGET_bin    = BIN_DISK
TARGET_dos0   = DOS0
TARGET_dos1   = DOS1
TARGET_dos2   = DOS2

MODULES = arkos/akg_player arkos/akm_player arkos/aky_12ch_player \
	arkos/aky_6ch_player arkos/aky_9ch_player arkos/aky_darky_player \
	arkos/aky_player audio/opl4 audio/opna ayfx/ayfx_player bios clock compress \
	compress/bitbuster compress/bitbuster2 compress/bitbuster2_vram \
	compress/bitbuster_vram compress/lz48 compress/lz48_vram compress/pletter \
	compress/pletter_vram compress/rle0 compress/rle0_vram compress/rle4 \
	compress/rle4_vram compress/rle8 compress/rle8_vram \
	compress/rleb compress/rleb_vram compress/unpack_vram \
	compress/zx0 compress/zx0_vram compress_vram crypt debug device/joymega \
	device/jsx device/lightgun device/lightgun_calib device/msx-hid \
	device/ninjatap device/pac device/paddle device/printer dos dos_mapper draw \
	fsm game/bitfield game/menu game/pawn game/sequence game/state input \
	input_manager localize math memory mgc/mgc_player mgv/mgv_player msx-audio \
	msx-music msxi/msxi_unpack ndp/ndp_player network/obsonet pcm/pcmenc \
	pcm/pcmplay print psg pt3/pt3_player scc scroll sprite_fx string system \
	tile tool/disk_save tool/file tool/jis tool/kanji tool/mem_op tool/qrcode \
	tool/reg tool/sign tool/tcl trilo/trilo_scc_player v9990 vdp \
	vgm/lvgm_player vgm/vgm_player wyz/wyz_player \
	joystick keyboard mouse standalone/ayfx_player tool/qrcode_tiny \
	wyz/wyz_player2

# the modules that change with the program class (measured: the same in
# every machine)
CLASSMODULES = bios dos game/state input_manager tool/file tool/reg vgm/vgm_player

# the modules in a library of their own: the ones with the functions of
# another (input, joystick, keyboard and mouse; ayfx/ayfx_player and
# standalone/ayfx_player; tool/qrcode and tool/qrcode_tiny; wyz/wyz_player
# and wyz/wyz_player2) and the ones that change with the application
# signature (SIGNMODULES)
SIGNMODULES = clock device/pac tool/disk_save
OWNMODULES  = input joystick keyboard mouse ayfx/ayfx_player standalone/ayfx_player \
	tool/qrcode tool/qrcode_tiny wyz/wyz_player wyz/wyz_player2 $(SIGNMODULES)

# the machines a library supports (MSX_<MACHINE> of config_option.h); the
# other machines of msxgl.mk use one of these libraries
SHOW_1    = MSX1
SHOW_12   = MSX1/MSX2
SHOW_2    = MSX2
SHOW_122P = MSX1/MSX2/MSX2+
SHOW_2P   = MSX2+
ifeq ($(SHOW_$(MACHINE)),)
$(error MACHINE=$(MACHINE): the libraries are 1 12 2 122P 2P)
endif

CFLAGS = --target=z80-bare -nostartfiles -O2 -DMSX_VERSION=MSX_$(MACHINE) \
	-I$(SRC) -I$(CONTENT) -I$(CONFIG)

# a module out of a class or a machine
#   tool/file  the files of MSX-DOS 2
#   tile, mgv/mgv_player  the bitmap modes of MSX2
all:
	@set -e; \
	if ! $(MSXTOOL) newer $(OUT)/libmsxgl.a $(SRC) $(CONTENT) $(CONFIG); then exit 0; fi; \
	echo "libmsxgl: Building for $(SHOW_$(MACHINE))"; \
	$(MSXTOOL) rm $(OBJ) $(OUT); $(MSXTOOL) mkdir $(OBJ) $(OUT); \
	cc() { \
		$(ALEFC) $(CFLAGS) -DTARGET=TARGET_$$1 -DAPP_SIGN=$$2 -c -o $$3.o $(SRC)/$$4.c; \
		objs=$$3.o; \
		if [ -f $(SRC)/$$4.asm ]; then \
			$(ALEFC) $(CFLAGS) -DTARGET=TARGET_$$1 -c -x assembler-with-cpp -o $${3}_asm.o $(SRC)/$$4.asm; \
			objs="$$objs $${3}_asm.o"; \
		fi; \
	}; \
	name() { \
		n=$$1; while :; do case $$n in */*) n=$${n%%/*}_$${n#*/};; *) break;; esac; done; \
	}; \
	common=; \
	for m in $(MODULES); do \
		case " $(CLASSMODULES) " in *" $$m "*) continue;; esac; \
		case $$m in tile|mgv/mgv_player) [ $(MACHINE) != 1 ] || continue;; esac; \
		name $$m; \
		cc $(TARGET_rom) 0 $(OBJ)/$$n $$m; \
		case " $(OWNMODULES) " in \
		*" $$m "*) $(MSXTOOL) ar $(OUT)/libmsxgl-$$n.a $$objs;; \
		*) common="$$common $$objs";; \
		esac; \
	done; \
	for m in $(SIGNMODULES); do \
		name $$m; \
		cc $(TARGET_rom) 1 $(OBJ)/$${n}_sign $$m; \
		$(MSXTOOL) ar $(OUT)/libmsxgl-$$n-sign.a $$objs; \
	done; \
	for c in $(CLASSES); do \
		case $$c in \
		rom) t=$(TARGET_rom);; romisr) t=$(TARGET_romisr);; bin) t=$(TARGET_bin);; \
		dos0) t=$(TARGET_dos0);; dos1) t=$(TARGET_dos1);; dos2) t=$(TARGET_dos2);; \
		esac; \
		$(MSXTOOL) mkdir $(OBJ)/$$c; class=; \
		for m in $(CLASSMODULES); do \
			case $$m in tool/file) [ $$c = dos2 ] || continue;; esac; \
			name $$m; \
			cc $$t 0 $(OBJ)/$$c/$$n $$m; \
			class="$$class $$objs"; \
		done; \
		$(MSXTOOL) ar $(OUT)/libmsxgl-$$c.a $$class; \
	done; \
	$(MSXTOOL) ar $(OUT)/libmsxgl.a $$common
