# Rules of an MSXgl program
#
# MSXgl (MSXGL) has the headers (include/), the library options
# (config/msxgl_config.h), the libraries (lib/<machine>/), the crt0
# sources (crt0/), the program formats (target/), the MSX-DOS files (dos/)
# and these rules; the tools (msxtool, msxdsk, msximg, msxloc, msxzip) are on the
# PATH (or in MSXBIN, a directory ending in /). Only make, alefc, the
# shell's own commands and these tools are used.
#
# The Makefile of a project sets
#   NAME        the program                       template
#   SRCS        its sources, .c or .asm           template.c
#   MODULES     the engine modules it uses        system bios vdp print input memory
#               (the library has them all: MODULES picks an alternative
#               module, joystick for input...)
#   MACHINE     1 2 12 2K 2P 22P 122P TR 0 2PP TRP 3   1
#   TARGET      a file of target/                 ROM_32K
#   MSXGL       where MSXgl is (the project sets it from the alefc in use:
#               its bin/../lib/msxgl)
# and the options that change, then includes this file:
#   ROMSIZE     size of a mapped ROM, in KB       128
#   MAINSEGS    segments of the main program      the mapper's
#   SEGMENTS    base of the segment sources       NAME: NAME_s<seg>_b<bank>.c, NAME_p<page>.c
#   RAWFILES    data in segments                  <segment>:<file> ...
#   CHECKVERSION  1: the boot checks MACHINE      0
#   ROMSIGN     1: the ROM signature              0
#   APPSIGN     1: the application signature      0
#   APPCOMPANY, APPID  its two characters each    GL, 00
#   SKIPBOOT    SKIP_NONE SKIP_ALL SKIP_DELAY     SKIP_NONE
#   SKIPKEY     key that skips the boot           ESC
#   DELAYBOOT, BANKEDCALL, BIOSRELEASE  0 or 1    0
#   DOSARGS     1: parse the MSX-DOS arguments    1
#   RAMISR      RAMISR_NONE RAMISR_PAGE0 RAMISR_SEGMENT0 RAMISR_PAGE3
#   ISR         VBLANK VHBLANK V9990 ALL          VBLANK
#   CODEADDR, RAMADDR  forced addresses           the target's (a program
#               not in ROM: its variables after the code; with RAMADDR at
#               that address, .data copied there by the crt0)
#   DISKFILES, DISKSIZE  files of a disk, 720K or 360K
#   COPYTO      a copy of the program
#   BUILD       where it is built                 build (the project's)
#   LOCFILES    the .ini files of its localization: LOCOUTPUT made from
#               them (msxloc) before the program
#   LOCOUTPUT, LOCSTRUCT  the header and its table  localization.h, g_LocData
#   LOCSPLIT    1: the numbers in LOCOUTPUT's _def.h   0
#   OPTIM       SPEED SIZE DEFAULT: what the compiler favours in the
#               project's sources (SIZE puts code repeated in a unit into
#               routines: smaller, a little slower; the library is built
#               for speed)                        SPEED
#   DEBUG       1: BUILD/NAME.elf beside the program, for the debugger
#               (alefc -g): the lines of the sources, the symbols, the
#               segments; the program is the same  0
#   VIDEO_FREQ  AUTO: use the machine/BIOS frequency; 50HZ or 60HZ force
#               the VDP cadence (not an analogue colour standard)       AUTO
#   FMSX, GDB     the emulator and the debugger of make debug   fmsx, gdb
#   FMSXFLAGS   fMSX options (MACHINE and VIDEO_FREQ by default)
#   OPTIONS     engine options of config/msxgl_config.h given by the
#               project: NAME=value ... (no spaces in a value)
#   ADDLIBS     libraries of other projects (TARGET=LIB) to link, with their
#               paths: the program has the MODULES that they use
#   LIBFOR      with TARGET=LIB, a target of the programs that will use it
#                                                 ROM_32K
#   LIBSRC      the engine sources: the library made in BUILD from them,
#               the MODULES only, with OPTIONS (in an MSXgl-alef tree)
#   UNITY       1 (with LIBSRC): the C sources and the modules one unit
#               (code repeated across them shared by the compiler)  0
#
# OPTIONS are for the project's sources; the installed library has the
# options of config/msxgl_config.h (with LIBSRC, OPTIONS too).
# Everything made goes into the project's build/; make clean removes it.

include $(MSXGL)/target/$(TARGET).mk

# the parts of a module in a file of their own, <module>_<part>: a program has
# them only when it calls their functions
WITHVRAM      = compress compress/bitbuster compress/bitbuster2 compress/lz48 \
	compress/pletter compress/rle0 compress/rle4 compress/rle8 compress/rleb \
	compress/zx0
PARTS         = $(patsubst %,%_vram,$(filter $(WITHVRAM),$(MODULES))) \
	$(if $(filter $(WITHVRAM),$(MODULES)),compress/unpack_vram) \
	$(if $(filter device/lightgun,$(MODULES)),device/lightgun_calib)
MODULES      := $(MODULES) $(filter-out $(MODULES),$(PARTS))

ALEFC        ?= alefc
MACHINE      ?= 1
ROMSIZE      ?= 128
MAINSEGS     ?= $(SEGS)
SEGMENTS     ?= $(NAME)
CHECKVERSION ?= 0
ROMSIGN      ?= 0
FORCESIGN    ?= 0
SIGNTEXT     ?= ""
APPSIGN      ?= 0
APPCOMPANY   ?= GL
APPID        ?= 00
SKIPBOOT     ?= SKIP_NONE
SKIPKEY      ?= ESC
DELAYBOOT    ?= 0
BANKEDCALL   ?= 0
BIOSRELEASE  ?= 0
DOSARGS      ?= 1
DOSISR       ?= 0
RAMISR       ?= RAMISR_NONE
ISR          ?= VBLANK
HASISR       ?= 0
MAPPER       ?= ROM_PLAIN
CODEADDR     ?= $(ORG)
RAMADDR      ?= $(RAM)
DISKSIZE     ?= 720K
UNITY        ?= 0
OPTIM        ?= SPEED
DEBUG        ?= 0
VIDEO_FREQ   ?= AUTO
VIDEO_FREQ_VALUE_AUTO = 0
VIDEO_FREQ_VALUE_50HZ = 1
VIDEO_FREQ_VALUE_60HZ = 2
LOCOUTPUT    ?= localization.h
LOCSTRUCT    ?= g_LocData
LOCSPLIT     ?= 0
BUILD        ?= build
MSXBIN       ?=

INC     = $(MSXGL)/include
CONFIG  = $(MSXGL)/config
CRT0DIR = $(MSXGL)/crt0
DOS     = $(MSXGL)/dos
OPT_SPEED    = -O2
OPT_SIZE     = -Os
OPT_DEFAULT  =
DEBUG_0      =
DEBUG_1      = -g
MSXTOOL = $(MSXBIN)msxtool
# the library of the machine: the machines with the same engine code share one
LIBMACHINE_1    = 1
LIBMACHINE_12   = 12
LIBMACHINE_2    = 2
LIBMACHINE_2K   = 2
LIBMACHINE_122P = 122P
LIBMACHINE_2P   = 2P
LIBMACHINE_22P  = 2P
LIBMACHINE_TR   = 2P
LIBMACHINE_0    = 2P
LIBMACHINE_2PP  = 2P
LIBMACHINE_TRP  = 2P
LIBMACHINE_3    = 2P
LIBDIR  = $(MSXGL)/lib/$(LIBMACHINE_$(MACHINE))
ifeq ($(LIBMACHINE_$(MACHINE)),)
$(error MACHINE=$(MACHINE): not one of 1 2 12 2K 2P 22P 122P TR 0 2PP TRP 3)
endif
# the boot knows no MSXVER of the Korean MSX2, the MSX turbo R+ and the MSX3
ifeq ($(CHECKVERSION),1)
ifneq ($(filter 2K TRP 3,$(MACHINE)),)
$(error CHECKVERSION=1: the boot cannot check MACHINE=$(MACHINE))
endif
endif
ifeq ($(DEBUG_$(DEBUG))$(filter 0,$(DEBUG)),)
$(error DEBUG=$(DEBUG): not 0 or 1)
endif
ifeq ($(filter $(VIDEO_FREQ),AUTO 50HZ 60HZ),)
$(error VIDEO_FREQ=$(VIDEO_FREQ): not one of AUTO 50HZ 60HZ)
endif
ifneq ($(filter VDP_INIT_50HZ=%,$(OPTIONS)),)
$(error VDP_INIT_50HZ in OPTIONS is obsolete; use VIDEO_FREQ=AUTO, 50HZ or 60HZ)
endif
CFLAGS  = --target=z80-bare -nostartfiles $(OPT_$(OPTIM)) $(DEBUG_$(DEBUG)) -DTARGET=TARGET_$(TARGETNAME) \
	-DROM_SIZE=$(ROMSIZE) -DMSX_VERSION=MSX_$(MACHINE) -DAPP_SIGN=$(APPSIGN) \
	-DVIDEO_FREQ=VIDEO_FREQ_$(VIDEO_FREQ) \
	-I$(BUILD) -I. $(LIBSRC:%=-I%) -I$(INC) -I$(CONFIG) $(OPTIONS:%=-D'%') -Wa,-I.
CRT0FLAGS = --target=z80-bare -I$(CRT0DIR) -DADDR_BOOT=$(CODEADDR) \
	-DROM_MAPPER=$(MAPPER) -DROM_SKIP=$(SKIPBOOT) -DROM_SKIP_KEY=KEY_$(SKIPKEY) \
	-DROM_DELAY=$(DELAYBOOT) -DROM_BCALL=$(BANKEDCALL) -DROM_RAMISR=$(RAMISR) \
	-DROM_ISR=ISR_$(ISR) -DDOS_PARSEARG=$(DOSARGS) -DDOS_ISR=$(DOSISR) \
	-DCHECK_VERSION=$(CHECKVERSION) -DMACHINE=$(MACHINE) -DBIOS_RELEASE=$(BIOSRELEASE) \
	-DROM_SIGNATURE=$(ROMSIGN) -DROM_FORCESIGN=$(FORCESIGN) -DROM_SIGN_TEXT='$(SIGNTEXT)' \
	-DAPP_SIGN=$(APPSIGN) -DAPP_COMPANY=$(APPCOMPANY) -DAPP_ID=$(APPID) -DADDR_RAM=$(RAMADDR)
CRT0FLAGS += -DVIDEO_FREQ_VALUE=$(VIDEO_FREQ_VALUE_$(VIDEO_FREQ))
LDFLAGS = --target=z80-bare -nostartfiles $(DEBUG_$(DEBUG)) $(LINK) -Wl,-Map=$(BUILD)/$(NAME).map
ASM     = -x assembler-with-cpp
PROG    = $(BUILD)/$(if $(filter LIB,$(TARGET)),lib)$(NAME).$(EXT)

all: $(PROG) $(DISK:%=$(BUILD)/$(NAME).dsk)

ifeq ($(TARGET),LIB)
# The library: an object for each source, so a program has only the ones that
# it uses
$(PROG): $(SRCS) $(LOCFILES:%=$(LOCOUTPUT)) Makefile
	$(MSXTOOL) mkdir $(BUILD)/obj
	@set -e; objs=; for f in $(SRCS); do \
		o=$${f%.*}; o=$(BUILD)/obj/$${o##*/}.o; \
		case " $$objs " in *" $$o "*) echo "$(NAME): two sources with the name of $$f" >&2; exit 1;; esac; \
		case $$f in *.asm) x="$(ASM)";; *) x=;; esac; \
		echo $(ALEFC) $(CFLAGS) -c -o $$o $$x $$f; \
		$(ALEFC) $(CFLAGS) -c -o $$o $$x $$f; \
		objs="$$objs $$o"; \
	done; \
	echo $(MSXTOOL) ar $@ $$objs; $(MSXTOOL) ar $@ $$objs; \
	if [ -n "$(COPYTO)" ]; then echo $(MSXTOOL) cp $@ $(COPYTO); $(MSXTOOL) cp $@ $(COPYTO); fi
else
# The program: its sources and the segments of the target, linked with the
# crt0 and the engine libraries: the one of the program class, the ones of
# the modules of MODULES that have one (their -sign one with APPSIGN), the
# common one
$(PROG): $(BUILD)/crt0.o $(BUILD)/crt0_isr.o $(BUILD)/__msxgl_video_frequency.o $(BUILD)/layout.mem $(LIBDIR)/libmsxgl.a \
		$(LIBSRC:%=$(BUILD)/libmsxgl.a) $(SRCS) $(ADDLIBS) $(LOCFILES:%=$(LOCOUTPUT))
	@set -e; objs=; srcs="$(SRCS)"; \
	if [ -z "$(LIBSRC)" ] && [ -n "$(OPTIONS)" ]; then \
		echo "$(NAME): OPTIONS are for the program; the library has the options of $(CONFIG)/msxgl_config.h"; \
	fi; \
	if [ $(UNITY) = 1 ]; then \
		u=$(BUILD)/$(NAME)_unit.c; srcs=$$u; \
		echo "/* $(NAME): the modules and the program, one unit */" > $$u; \
		for f in $(MODULES:%=$(LIBSRC)/%.c) $(SRCS); do \
			case $$f in \
			*.c) echo "#include \"$$f\"" >> $$u;; \
			*) srcs="$$srcs $$f";; \
			esac; \
		done; \
	fi; \
	while read f; do srcs="$$srcs $$f"; done < $(BUILD)/segments; \
	for f in $$srcs; do \
		o=$${f%.*}; o=$(BUILD)/$${o##*/}.o; \
		case $$f in *.asm) x="$(ASM)";; *) x=;; esac; \
		echo $(ALEFC) $(CFLAGS) -c -o $$o $$x $$f; \
		$(ALEFC) $(CFLAGS) -c -o $$o $$x $$f; \
		objs="$$objs $$o"; \
	done; \
	isr=$(BUILD)/crt0_isr.o; \
	[ $(HASISR) = 1 ] && [ $(RAMISR) != RAMISR_PAGE3 ] || isr=; \
	libs=-lmsxgl-$(LIBCLASS); \
	for m in $(MODULES); do \
		n=$$m; while :; do case $$n in */*) n=$${n%%/*}_$${n#*/};; *) break;; esac; done; \
		if [ $(APPSIGN) = 1 ] && [ -f $(LIBDIR)/libmsxgl-$$n-sign.a ]; then libs="$$libs -lmsxgl-$$n-sign"; \
		elif [ -f $(LIBDIR)/libmsxgl-$$n.a ]; then libs="$$libs -lmsxgl-$$n"; fi; \
	done; \
	[ -z "$(LIBSRC)" ] || libs=; \
	echo $(ALEFC) $(LDFLAGS) -o $@ $(BUILD)/crt0.o $(BUILD)/__msxgl_video_frequency.o $$isr $$objs $(ADDLIBS) -L$(BUILD) -L$(LIBDIR) $$libs -lmsxgl; \
	$(ALEFC) $(LDFLAGS) -o $@ $(BUILD)/crt0.o $(BUILD)/__msxgl_video_frequency.o $$isr $$objs $(ADDLIBS) -L$(BUILD) -L$(LIBDIR) $$libs -lmsxgl; \
	if [ -n "$(COPYTO)" ]; then echo $(MSXTOOL) cp $@ $(COPYTO); $(MSXTOOL) cp $@ $(COPYTO); fi
endif

# With LIBSRC: the engine modules, each with its .asm part when it has one
$(BUILD)/libmsxgl.a: $(MODULES:%=$(LIBSRC)/%.c) Makefile $(MSXGL)/target/$(TARGET).mk
	$(MSXTOOL) rm $(BUILD)/lib $@
	$(MSXTOOL) mkdir $(BUILD)/lib
	@set -e; objs=; for m in $(MODULES); do \
		o=$(BUILD)/lib/$${m##*/}; \
		if [ $(UNITY) != 1 ]; then \
			objs="$$objs $$o.o"; \
			echo $(ALEFC) $(CFLAGS) -c -o $$o.o $(LIBSRC)/$$m.c; \
			$(ALEFC) $(CFLAGS) -c -o $$o.o $(LIBSRC)/$$m.c; \
		fi; \
		if [ -f $(LIBSRC)/$$m.asm ]; then \
			echo $(ALEFC) $(CFLAGS) -c -o $${o}_asm.o $(ASM) $(LIBSRC)/$$m.asm; \
			$(ALEFC) $(CFLAGS) -c -o $${o}_asm.o $(ASM) $(LIBSRC)/$$m.asm; \
			objs="$$objs $${o}_asm.o"; \
		fi; \
	done; \
	echo $(MSXTOOL) ar $@ $$objs; $(MSXTOOL) ar $@ $$objs

$(BUILD)/crt0.o: $(CRT0DIR)/$(CRT0).asm Makefile
	$(MSXTOOL) mkdir $(BUILD)
	$(ALEFC) $(CRT0FLAGS) -c -o $@ $(ASM) $(CRT0DIR)/$(CRT0).asm

.PHONY: FORCE_VIDEO_FREQ
FORCE_VIDEO_FREQ:

$(BUILD)/__msxgl_video_frequency.o: $(CRT0DIR)/video_frequency.asm Makefile FORCE_VIDEO_FREQ
	$(MSXTOOL) mkdir $(BUILD)
	$(ALEFC) $(CRT0FLAGS) -c -o $@ $(ASM) $(CRT0DIR)/video_frequency.asm

# the ISR of page 0 (a ROM of 48 or 64 KB, a NEO mapper)
$(BUILD)/crt0_isr.o: $(CRT0DIR)/crt0_isr_p0.asm Makefile
	$(MSXTOOL) mkdir $(BUILD)
	$(ALEFC) $(CRT0FLAGS) -c -o $@ $(ASM) $(CRT0DIR)/crt0_isr_p0.asm

# The memory script of a ROM: the code, the RAM of .data and .bss up to the
# system variables, the image filled with 0xFF; the ISR of page 0, the
# segments (mapped ROM) or pages (plain ROM) of the target, the raw files.
# BUILD/segments lists the segment sources, BUILD/NAME_rawdef.h where each
# raw file is.
$(BUILD)/layout.mem: Makefile $(MSXGL)/target/$(TARGET).mk
	$(MSXTOOL) mkdir $(BUILD)
	@set -e; mem=$@; : > $(BUILD)/segments; \
	ram=$$(($(RAMADDR)+0)); isr=$(HASISR); \
	if [ $(RAMISR) = RAMISR_PAGE3 ]; then ram=$$((ram + 0x1C4)); isr=0; fi; \
	segsize=$$(($(FILL)+0)); fill=$$segsize; image=0; \
	if [ $(MAPPER) != ROM_PLAIN ]; then \
		fill=$$((segsize * $(MAINSEGS))); image=$$(($(ROMSIZE) * 1024)); \
	fi; \
	{ \
	echo "# $(NAME): $(TARGETNAME)"; \
	if [ -z "$(FILL)" ]; then \
		code=$$(($(CODEADDR)+0)); \
		if [ $$ram = 0 ]; then \
			echo "# not a ROM: the code and the variables at $(CODEADDR)"; \
			printf 'MEMORY\n{\n\tCODE 0x%04X 0x%X\n}\n' $$code $$((0x10000 - code)); \
		else \
			echo "# not a ROM: the code at $(CODEADDR), the variables at $(RAMADDR)"; \
			if [ $$ram -gt $$code ]; then cs=$$((ram - code)); rs=$$((0x10000 - ram)); \
			else cs=$$((0x10000 - code)); rs=$$((code - ram)); fi; \
			printf 'MEMORY\n{\n\tCODE 0x%04X 0x%X\n\tRAM 0x%04X 0x%X\n}\nLOAD CODE\n' $$code $$cs $$ram $$rs; \
		fi; \
	elif [ "$(ORG)" = 0x0000 ]; then \
		printf 'MEMORY\n{\n\tROM 0x4000 0x8000\n\tRAM 0x%04X 0x%X\n}\n' $$ram $$((0xF380 - ram)); \
		printf 'LOAD ROM AT 0x4000\nFILL 0xFF\nIMAGE 0x%X\n' $$fill; \
		[ $$isr = 0 ] || echo "SEGMENT 0x0000 0x0000 0x100 crt0_isr.o"; \
	else \
		printf 'MEMORY\n{\n\tROM $(ORG) 0x%X\n\tRAM 0x%04X 0x%X\n}\n' $$fill $$ram $$((0xF380 - ram)); \
		printf 'LOAD ROM\nFILL 0xFF\n'; \
		[ $$image = 0 ] || printf 'IMAGE 0x%X\n' $$image; \
		[ $$isr = 0 ] || printf 'SEGMENT 0x%X 0x0000 0x100 crt0_isr.o\n' $$(($(ISRSEG) * segsize)); \
	fi; \
	for f in $(SEGMENTS)_s*_b*.c $(SEGMENTS)_s*_b*.asm $(SEGMENTS)_p*.c $(SEGMENTS)_p*.asm; do \
		[ -f "$$f" ] && [ -n "$(FILL)" ] || continue; \
		b=$${f%.*}; b=$${b##*/}; \
		case $$b in \
		*_s*_b*) \
			bank=$${b##*_b}; seg=$${b%_b*}; seg=$${seg##*_s}; \
			[ $(MAPPER) != ROM_PLAIN ] && [ $$seg -ge 1 ] && [ $$seg -lt $$((image / segsize)) ] || continue; \
			set -- $(BANKS) - - - - - -; shift $$bank; [ $$1 != - ] || continue; \
			vma=$$1; \
			[ $$isr = 0 ] || [ $$bank != 0 ] || [ $$seg != $(ISRSEG) ] || vma=0x0100; \
			off=$$((seg * segsize + (vma & (segsize - 1)))); size=$$((segsize - (vma & (segsize - 1))));; \
		*_p*) \
			page=$${b##*_p}; \
			if [ $(MAPPER) != ROM_PLAIN ]; then \
				[ $$page = 0 ] && [ $(RAMISR) = RAMISR_SEGMENT0 ] && [ "$(PAGE0SEG)" != - ] || continue; \
				vma=0x0100; off=$$(($(PAGE0SEG) * segsize + 0x100)); size=0x3F00; \
			else \
				set -- $(PAGES); [ $$page -ge $$1 ] && [ $$page -le $$2 ] || continue; \
				vma=$$((page * 0x4000)); \
				[ $$page != 0 ] || [ $$isr = 0 ] || vma=0x0100; \
				off=$$((vma - $(ORG))); size=$$((0x4000 - (vma & 0x3FFF))); \
			fi;; \
		*) continue;; \
		esac; \
		printf 'SEGMENT 0x%X 0x%04X 0x%X %s.o\n' $$off $$vma $$size $$b; \
		echo $$f >> $(BUILD)/segments; \
	done; \
	echo "// $(NAME): where each raw file is" > $(BUILD)/$(NAME)_rawdef.h; \
	for r in $(RAWFILES); do \
		seg=$${r%%:*}; file=$${r#*:}; size=`$(MSXTOOL) size $$file`; \
		eval "rel=\$${used_$$seg:-0}"; eval "used_$$seg=$$((rel + size))"; \
		id=`$(MSXTOOL) rawid $$file`; \
		printf '\n#define %s_SEG \t%d\n#define %s_REL \t0x%04X\n#define %s_ABS \t0x%04X\n#define %s_SIZE\t0x%04X\n' \
			$$id $$seg $$id $$rel $$id $$((seg * segsize + rel)) $$id $$size >> $(BUILD)/$(NAME)_rawdef.h; \
		[ -z "$(FILL)" ] || printf 'RAW 0x%X %s\n' $$((seg * segsize + rel)) $$file; \
	done; \
	} > $$mem

# The disk of a BASIC or MSX-DOS program (DISK: dos0 dos1 dos2 bin usr):
# the program, its autoexec, MSX-DOS, DISKFILES and the boot sector
$(BUILD)/$(NAME).dsk: $(PROG) $(BUILD)/bootsector.bin $(DISKFILES)
	@set -e; p=`printf %.8s $(NAME)`.$(EXT); a=$(BUILD)/autoexec; \
	case $(DISK) in \
	dos0) set -x; $(MSXBIN)msxdsk -o $@ -size $(DISKSIZE) -boot $(BUILD)/bootsector.bin \
		-n BOOTDISK.COM $(PROG) $(DISKFILES);; \
	dos1|dos2) \
		{ [ $(MACHINE) = 1 ] || printf 'MODE 80\r\n'; \
		  if [ $(DISK) = dos1 ]; then printf 'REM Generated by MSXgl\r\nREM Loading...\r\n'; \
		  else printf 'COLOR 15,0,0\r\nECHO Generated by MSXgl\r\nECHO Loading...\r\n'; fi; \
		  printf '%s\r\n' $(NAME); } > $$a; \
		if [ $(DISK) = dos1 ]; then sys="$(DOS)/COMMAND.COM $(DOS)/MSXDOS.SYS"; \
		else sys="$(DOS)/COMMAND2.COM $(DOS)/MSXDOS2.SYS"; fi; \
		set -x; $(MSXBIN)msxdsk -o $@ -size $(DISKSIZE) -boot $(DOS)/boot_$(DISK).bin \
			-n AUTOEXEC.BAT $$a -n $$p $(PROG) $$sys $(DISKFILES);; \
	bin|usr) \
		{ printf '10 CLS : KEY OFF\r\n'; \
		  if [ $(DISK) = usr ]; then \
			printf '20 PRINT"Loading USR..."\r\n30 DEF USR=&H%04X\r\n40 BLOAD"%s"\r\n50 PRINT"USR(0) routine insalled"\r\n' \
				$$(($(CODEADDR) + 7 + 4 * $(APPSIGN))) $$p; \
		  else printf '20 PRINT"Loading BIN..."\r\n30 BLOAD"%s",r\r\n' $$p; fi; } > $$a; \
		set -x; $(MSXBIN)msxdsk -o $@ -size $(DISKSIZE) -n AUTOEXEC.BAS $$a -n $$p $(PROG) $(DISKFILES);; \
	esac

# the boot sector of a DOS0 disk: it runs BOOTDISK.COM
$(BUILD)/bootsector.bin: $(CRT0DIR)/bootsector.asm Makefile
	$(MSXTOOL) mkdir $(BUILD)
	$(ALEFC) $(CRT0FLAGS) -c -o $(BUILD)/bootsector.o $(ASM) $(CRT0DIR)/bootsector.asm
	$(ALEFC) --target=z80-bare -nostartfiles --org=0xC000 -o $@ $(BUILD)/bootsector.o

# The localization header, from LOCFILES
LOCSPLIT_1 = -split
$(LOCOUTPUT): $(LOCFILES)
	$(MSXBIN)msxloc -o $@ -s $(LOCSTRUCT) $(LOCSPLIT_$(LOCSPLIT)) $(LOCFILES)

# make debug (DEBUG=1): the program in fMSX, which starts gdb on it
# (fmsx -debugger: the debugger on the terminal, the protocol on a
# pseudo-terminal of its own - no network); a ROM in cartridge A, other
# programs from the disk; the .elf beside the program
FMSX         ?= fmsx
GDB          ?= gdb
FMSXMACHINE_1    = -msx1
FMSXMACHINE_0    = -msx1
FMSXMACHINE_12   = -msx1
FMSXMACHINE_2    = -msx2
FMSXMACHINE_2K   = -msx2
FMSXMACHINE_2P   = -msx2+
FMSXMACHINE_22P  = -msx2+
FMSXMACHINE_122P = -msx2+
FMSXMACHINE_TR   = -msx2+
FMSXMACHINE_TRP  = -msx2+
FMSXMACHINE_2PP  = -msx2+
FMSXMACHINE_3    = -msx2+
FMSXVIDEO_AUTO   =
FMSXVIDEO_50HZ   = -pal
FMSXVIDEO_60HZ   = -ntsc
FMSXFLAGS    ?= $(FMSXMACHINE_$(MACHINE)) $(FMSXVIDEO_$(VIDEO_FREQ))
ifeq ($(VIDEO_FREQ),50HZ)
ifneq ($(filter -ntsc,$(FMSXFLAGS)),)
$(error VIDEO_FREQ=50HZ conflicts with -ntsc in FMSXFLAGS)
endif
ifeq ($(filter -pal,$(FMSXFLAGS)),)
$(warning VIDEO_FREQ=50HZ but FMSXFLAGS does not select a 50 Hz machine with -pal)
endif
endif
ifeq ($(VIDEO_FREQ),60HZ)
ifneq ($(filter -pal,$(FMSXFLAGS)),)
$(error VIDEO_FREQ=60HZ conflicts with -pal in FMSXFLAGS)
endif
ifeq ($(filter -ntsc,$(FMSXFLAGS)),)
$(warning VIDEO_FREQ=60HZ but FMSXFLAGS does not select a 60 Hz machine with -ntsc)
endif
endif

.PHONY: run debug
ifeq ($(TARGET),LIB)
run debug:
	@echo "$(NAME) is a library: run a program that uses it" >&2; exit 1
else
run: all
	$(FMSX) $(FMSXFLAGS) \
		$(if $(filter rom,$(EXT)),$(PROG),-diska $(BUILD)/$(NAME).dsk)

ifeq ($(DEBUG),1)
debug: all
	$(FMSX) $(FMSXFLAGS) -debugger "$(GDB)$(if $(filter rom,$(EXT)),, $(BUILD)/$(NAME).elf)" \
		$(if $(filter rom,$(EXT)),$(PROG),-diska $(BUILD)/$(NAME).dsk)
else
debug:
	@echo "make debug: with DEBUG=1 (the program's .elf)" >&2; exit 1
endif
endif

clean:
	$(MSXTOOL) rm build $(BUILD)
