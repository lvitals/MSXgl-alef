# Build system

*[Português](../pt-BR/build-system.md)* · [Index](README.md)

A project is a `Makefile` with variables that includes `msxgl.mk`. Nothing else
is generated or configured.

## Project commands

| Command | Effect |
|---|---|
| `make` | builds the program, and its disk |
| `make run` | runs it in the emulator |
| `make DEBUG=1 debug` | runs it under gdb |
| `make clean` | removes `build/` |

## Variables

### Program

| Variable | Default | Meaning |
|---|---|---|
| `NAME` | | program name |
| `SRCS` | | `.c` and `.asm` sources |
| `MODULES` | | engine modules, for example `vdp game/pawn` |
| `MACHINE` | `1` | `1 2 12 2K 2P 22P 122P TR 0 2PP TRP 3` |
| `TARGET` | | [program format](architecture.md#program-formats) |
| `BUILD` | `build` | output directory |
| `COPYTO` | | copies the program to this path |

`MACHINE` values: `1` MSX1, `2` MSX2, `2K` Korean MSX2, `2P` MSX2+, `TR` turbo
R, `0` MSX0, `2PP` MSX2++, `TRP` turbo R+, `3` MSX3. `12`, `22P` and `122P`
support each machine named, choosing at run time.

### Compilation

| Variable | Default | Meaning |
|---|---|---|
| `OPTIM` | `SPEED` | `SPEED` (`-O2`), `SIZE` (`-Os`) or `DEFAULT`, for your sources |
| `DEBUG` | `0` | `1` also writes `NAME.elf` for gdb; the program is identical |
| `OPTIONS` | | engine options, `NAME=value ...`, without spaces in a value |
| `LIBSRC` | | directory of the engine sources: compiles the `MODULES` with your `OPTIONS` and `OPTIM` |
| `ADDLIBS` | | [libraries](#libraries) of your own to link |
| `UNITY` | `0` | `1` with `LIBSRC`: engine and program compiled as a single unit, which is smaller |

### Libraries

`TARGET = LIB` makes `build/lib<NAME>.a` from `SRCS`, for code shared by several
programs:

```make
NAME    = boxes
SRCS    = boxes.c boxes_asm.asm
MACHINE = 1
TARGET  = LIB
LIBFOR  = ROM_32K
include $(MSXGL)/msxgl.mk
```

A program links it with `ADDLIBS = ../boxes/build/libboxes.a`, and takes from it
only the objects that it uses. The engine is not in the library: the program lists
in `MODULES` the ones that the library calls. `LIBFOR` is a format of these
programs, for the headers that depend on it; `MACHINE` and `OPTIONS` must be the
same on both sides. `projects/tests/library` is an example.

### Video

| Variable | Default | Meaning |
|---|---|---|
| `VIDEO_FREQ` | `AUTO` | `AUTO`, `50HZ` or `60HZ` ([details](making-a-game.md#50-and-60-hz)) |

### ROM

| Variable | Default | Meaning |
|---|---|---|
| `ROMSIZE` | `128` | size of a mapped ROM, in KB |
| `MAINSEGS` | the mapper's | segments of the main program |
| `SEGMENTS` | `NAME` | base name of the segment sources |
| `RAWFILES` | | `segment:file ...` |
| `BANKEDCALL` | `0` | `1` adds the `set_bank` and `get_bank` routines for assembly (segments 0 to 255) |

### Boot and interrupts

| Variable | Default | Meaning |
|---|---|---|
| `CHECKVERSION` | `0` | `1` checks the machine at boot; not with `2K`, `TRP`, `3` |
| `SKIPBOOT` | `SKIP_NONE` | `SKIP_ALL`: the key skips the ROM; `SKIP_DELAY`: it skips the disk |
| `SKIPKEY` | `ESC` | `F4 F5 ESC TAB STOP BS SELECT RETURN` |
| `DELAYBOOT` | `0` | `1` starts the ROM after the disk system |
| `ISR` | `VBLANK` | `VBLANK VHBLANK V9990 ALL` |
| `RAMISR` | `RAMISR_NONE` | `RAMISR_PAGE0 RAMISR_SEGMENT0 RAMISR_PAGE3` |
| `BIOSRELEASE` | `0` | `1` calls your `BIOS_OnRelease()` before the BIOS leaves page 0 |

See [Interrupts](architecture.md#interrupts).

### Signatures

| Variable | Default | Meaning |
|---|---|---|
| `ROMSIGN` | `0` | `1` writes the format of the ROM in it, for emulators and flashers |
| `APPSIGN` | `0` | `1` writes the application signature, which also protects the saves |
| `APPCOMPANY`, `APPID` | `GL`, `00` | its two characters each; use your own |

### Addresses

| Variable | Default | Meaning |
|---|---|---|
| `CODEADDR` | the target's | start of the program |
| `RAMADDR` | the target's | start of the variables |

### Disk and MSX-DOS

| Variable | Default | Meaning |
|---|---|---|
| `DISKFILES` | | files added to the disk |
| `DISKSIZE` | `720K` | `720K` or `360K` |
| `DOSARGS` | `1` | `1` passes `argc` and `argv` to `main` |

### Localization

`LOCFILES`, `LOCOUTPUT` (`localization.h`), `LOCSTRUCT` (`g_LocData`) and
`LOCSPLIT` (`0`): see [Assets](assets.md#localization-msxloc).

### Location of the tools

| Variable | Default | Meaning |
|---|---|---|
| `ALEFC` | `alefc` | the compiler |
| `MSXGL` | installed SDK | the SDK |
| `MSXBIN` | installed tools | their directory, ending in `/` |
| `FMSX`, `GDB` | `fmsx`, `gdb` | emulator and debugger |
| `FMSXFLAGS` | from `MACHINE` and `VIDEO_FREQ` | emulator options; a contradiction with `VIDEO_FREQ` is an error |

## Engine options

`engine/config/msxgl_config.h` has all the options, with comments: screen
modes, sound buffers, features of each module. The installed libraries are
compiled with those values.

> **`OPTIONS` alone affects only your sources.** The precompiled library keeps
> its own values, and the build says so. If an option changes the size of a
> structure or the code of a module, your program and the library disagree.
> For example, `PAWN_USE_RT_LOAD` adds a field to `Pawn`.

To really change an option, compile the engine with the project:

```make
MODULES = system bios vdp print input memory game/pawn math sprite_fx
OPTIONS = PAWN_USE_RT_LOAD=TRUE PAWN_USE_SPRT_FX=TRUE
LIBSRC  = /path/to/msxgl-alef/engine/src
```

With `LIBSRC`, list in `MODULES` **every** module used, including those that
others need; the linker names what is missing.

For everything you build, edit `msxgl_config.h` instead, and rebuild and
reinstall the SDK.

Options worth knowing:

| Option | Default | Effect |
|---|---|---|
| `VDP_ISR_SAFE_MODE` | `VDP_ISR_SAFE_DEFAULT` | protection of VDP accesses against interrupts |
| `GAME_USE_SYNC_50HZ` | `TRUE` | 50 logic frames per second on 60 Hz machines |
| `PAWN_TILEMAP_SRC`, `PAWN_BORDER_*`, `PAWN_COL_*` | by machine | collisions |
| `PSG_ACCESS` | `PSG_INDIRECT` | buffer sent by `PSG_Apply()`, or direct |
| `PSG_CHIP` | `PSG_INTERNAL` | sum of the PSG to use, see [several PSG](audio.md#several-psg) |
| `AKY_USE_SFX` | `FALSE` | sound effects in the Arkos AKY players |
| `LIGHTGUN_DRIVER` | all | the light guns to support |
| `LIGHTGUN_FRAME_DURATION`, `LIGHTGUN_FRAME_LATENCY` | 2, 4 | detection of the Phenix, in frames |
| `LIGHTGUN_USE_UPDATE`, `LIGHTGUN_USE_CALIBRATE` | `TRUE` | detection of the Phenix, and its calibration |
| `PSG_`, `SCC_`, `MSXMUSIC_`, `MSXAUDIO_`, `OPL4_`, `OPNA_USE_CHANNEL` | `FALSE` | state of the channels |
| `OPL4_USE_WAVE`, `OPL4_USE_RESUME` | `TRUE` | wave memory of the Moonsound; pause and resume |
| `OPNA_USE_ADPCM`, `OPNA_USE_RESUME` | `TRUE` | samples of the Makoto; pause and resume |
| `VGM_USE_*`, `LVGM_USE_*` | common chips | chips of the VGM and lVGM players |
| `AYFX_BUFFER` | `AYFX_BUFFER_PT3` | where the effects are written |
| `ARKOS_BUFFER_ADDR` | by machine | variables of the Arkos players |
| `SCROLL_SRC_*`, `SCROLL_DST_*` | 128×24, 32×20 | map and window of the scroll |
| `PRINT_COLOR_NUM` | 8 or 12 | color lines of the characters |
| `MEM_USE_FASTCOPY`, `MEM_USE_FASTSET` | `FALSE` | unrolled copies |
| `RANDOM_8_METHOD`, `RANDOM_16_METHOD` | Ion, XOR shift | random generator |

## When the program does not fit

In order of effort:

1. Make sure tables are `const`, and compress the data.
2. `OPTIM = SIZE`: repeated code becomes routines; smaller, a little slower.
3. `LIBSRC` with the features you do not use disabled in `OPTIONS`
   (`VDP_USE_MODE_G5=FALSE PRINT_USE_FORMAT=FALSE`...). `projects/targets` has a
   minimal set, for 8 KB ROMs.
4. `UNITY = 1`.
5. A mapped ROM, with the data in segments.

## Dependencies

The program is rebuilt when `SRCS`, the `Makefile` or the library changes. The
build **does not follow** headers, segment sources, raw files or variables given
on the command line. Add the ones you edit, after the `include`:

```make
include $(MSXGL)/msxgl.mk
$(PROG): $(wildcard *.h content/*.h mygame_s*_b*.c)
```

A new segment source, a raw file of another size, or a new `TARGET` or
`MACHINE` on the command line requires `make clean`.

To build several variants, give each its directory:

```sh
make MACHINE=2 VIDEO_FREQ=50HZ BUILD=build/pal
```

## Tools

| Tool | Use |
|---|---|
| `msxtool` | the build's file work: `mkdir`, `rm`, `cp`, `ar`, `size`, `newer`, `rawid` |
| `msxdsk` | FAT12 disk image: `msxdsk -o out.dsk [-size 720\|360] [-boot file] [-n NAME] files...` |
| `msximg` | PNG to C tables or raw files, for every screen mode ([Assets](assets.md#images-msximg)) |
| `msxloc` | texts to C tables ([Assets](assets.md#localization-msxloc)) |
| `msxzip` | packer: ZX0, Pletter, Bitbuster, LZ48 and RLE ([Assets](assets.md#compression)) |

They are C99 programs with no dependencies.

## Building the SDK

| Command, at the root | Effect |
|---|---|
| `make -j4` | tools and libraries in `build/msxgl` |
| `make libs`, `make lib-2` | the libraries, or those of one machine |
| `make projects` | templates, samples, formats and tests |
| `make install`, `make uninstall` | `PREFIX`, `DESTDIR` |
| `make clean` | removes the SDK and every project build |

The libraries are rebuilt when a file of `engine/src`, `engine/content` or
`engine/config` is newer. After updating `alefc`, run `make clean`.
