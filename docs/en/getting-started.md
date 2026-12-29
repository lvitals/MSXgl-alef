# Getting started

*[Português](../pt-BR/getting-started.md)* · [Index](README.md)

## Requirements

| Program | Use |
|---|---|
| GNU `make`, a POSIX shell | the build |
| [`alefc`](https://github.com/lvitals/alef) | compiler, assembler and linker, for the MSX and for the host tools |
| an MSX emulator | `make run` calls `fmsx`; any emulator loads the ROMs |
| `gdb` | only for `make debug` |

Build and install `alefc` from its repository, then check it:

```sh
alefc --print-prefix      # for example /usr/local
```

## Installing the SDK

```sh
make -j4
sudo make install
```

The SDK goes to `PREFIX/lib/msxgl` and the tools (`msxtool`, `msxdsk`,
`msximg`, `msxloc`, `msxzip`) to `PREFIX/bin`. `PREFIX` is where the `alefc` in use is
installed. `DESTDIR` stages a package:

```sh
make install DESTDIR=/tmp/pkg PREFIX=/usr
```

### Without installing

Point the project at the SDK in the tree. `MSXBIN` must end in `/`:

```sh
cd projects/template
make MSXGL=../../build/msxgl MSXBIN=../../build/msxgl/bin/
```

Use `ALEFC=/path/to/alefc` for a compiler that is not on the `PATH`.

## Your first project

1. Copy a template: `projects/template` (MSX1) or `projects/template_msx2`.
   Installed copies are in `PREFIX/lib/msxgl/templates/`.
2. Edit the `Makefile`:

```make
NAME         = mygame
SRCS         = mygame.c
MODULES      = system bios vdp print input memory
MACHINE      = 1
TARGET       = ROM_32K
CHECKVERSION = 1

ALEFC        ?= alefc
ALEFPREFIX   != $(ALEFC) --print-prefix
MSXGL        ?= $(ALEFPREFIX)/lib/msxgl
MSXBIN       ?= $(ALEFPREFIX)/bin/
include $(MSXGL)/msxgl.mk
```

3. Rename `template.c` to `mygame.c` and run `make`.

| Variable | Meaning |
|---|---|
| `NAME` | program name; the output is `build/NAME.rom` (or `.com`, `.bin`) |
| `SRCS` | your `.c` and `.asm` files |
| `MODULES` | the engine modules you use |
| `MACHINE` | minimum machine: `1`, `2`, `2P`, `TR`, or combinations such as `12` |
| `TARGET` | program format: `ROM_32K`, `ROM_ASCII8`, `DOS1`... |

[Build system](build-system.md) lists all the others.

## What the build produces

| File in `build/` | Contents |
|---|---|
| `NAME.rom` / `.com` / `.bin` | the program |
| `NAME.dsk` | the disk image (MSX-DOS and BASIC formats) |
| `NAME.map` | address of every symbol |
| `layout.mem` | the memory layout given to the linker |
| `NAME_rawdef.h` | positions of the `RAWFILES` data |
| `NAME.elf` | symbols and lines for gdb (`DEBUG=1`) |

## Running

```sh
make run
```

It starts `fmsx` with a machine that matches `MACHINE` and `VIDEO_FREQ`.
Override `FMSX` or `FMSXFLAGS` as needed. By hand:

| Program | fMSX command |
|---|---|
| plain ROM | `fmsx build/mygame.rom` |
| MSX2 | `fmsx -msx2 build/mygame.rom` |
| Konami SCC mapper | `fmsx -rom 2 build/mygame.rom` |
| ASCII8 mapper | `fmsx -rom 4 build/mygame.rom` |
| ASCII16 mapper | `fmsx -rom 5 build/mygame.rom` |
| MSX-DOS or BASIC | `fmsx -diska build/mygame.dsk` |

A mapped ROM does not say which mapper it uses. If one hangs at boot, select
the mapper explicitly in the emulator.

## Debugging

```sh
make clean
make DEBUG=1 debug
```

This needs an fMSX with the `-debugger` option. It opens gdb on the program,
with breakpoints by C line. See
[Performance and debugging](performance-and-debugging.md).

## Building the examples

```sh
make projects                                  # all, from the root
cd projects/samples && make s_game             # one sample
cd projects/targets && make ROM_48K            # one program format
```

These use the SDK in `build/msxgl`, so run `make` at the root first.
Building the samples also regenerates `projects/samples/content/loc_data.h`
and `sample.drv`. Their changes are harmless.

Next: [Making a game](making-a-game.md).
