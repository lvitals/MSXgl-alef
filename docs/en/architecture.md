# Architecture

*[Português](../pt-BR/architecture.md)* · [Index](README.md)

* [Memory of an MSX](#memory-of-an-msx)
* [Program formats](#program-formats)
* [Choosing a format](#choosing-a-format)
* [Boot](#boot)
* [RAM](#ram)
* [Interrupts](#interrupts)
* [ROM mappers](#rom-mappers)
* [Libraries](#libraries)

## Memory of an MSX

The Z80 sees 64 KB in four pages of 16 KB. Each page shows one *slot*: the
BIOS, a cartridge, the RAM...

| Page | Addresses | At boot |
|---|---|---|
| 0 | 0x0000–0x3FFF | BIOS |
| 1 | 0x4000–0x7FFF | cartridge |
| 2 | 0x8000–0xBFFF | cartridge or RAM |
| 3 | 0xC000–0xFFFF | RAM; the system uses it from 0xF380 up |

The 16 KB (MSX1) or 64–128 KB (MSX2) of video memory are apart, behind the VDP.

## Program formats

`TARGET` names a file in `engine/target/`:

| Target | Code | Variables | Notes |
|---|---|---|---|
| `ROM_8K`, `ROM_16K` | 0x4000 | 0x8000 | needs 32 KB of RAM |
| `ROM_8K_P2`, `ROM_16K_P2` | 0x8000 | 0xC000 | started in page 2 |
| `ROM_32K` | 0x4000–0xBFFF | 0xC000 | the usual choice |
| `ROM_48K`, `ROM_64K` | 0x4000–0xBFFF | 0xC000 | more data in pages 0 and 3 |
| `ROM_48K_ISR`, `ROM_64K_ISR` | the same | 0xC000 | own interrupt; page 0 is the cartridge |
| `ROM_ASCII8`, `ROM_KONAMI`, `ROM_KONAMI_SCC` | 0x4000–0xBFFF | 0xC000 | 8 KB segments, up to 2 MB |
| `ROM_ASCII16` | 0x4000–0xBFFF | 0xC000 | 16 KB segments, up to 4 MB |
| `ROM_NEO8`, `ROM_NEO16`, `ROM_ASCII16X`, `ROM_YAMANOOTO`, `ROM_POPOLON` | 0x4000–0xBFFF | 0xC000 | modern flash cartridges, over 256 segments |
| `DOS1`, `DOS2` | 0x0100 | after the code | `.com`, with a disk image |
| `DOS0` | 0x0100 | after the code | a disk that boots by itself, without MSX-DOS |
| `DOS2_MAPPER` | 0x4000 | 0xC000 | a mapped program in the RAM mapper of MSX-DOS 2 |
| `BIN_DISK`, `BIN_TAPE` | 0x8000 | after the code | for `BLOAD"...",R` |
| `BIN_USR` | 0xC000 | after the code | a `USR` routine for BASIC |
| `RAW` | `CODEADDR` | after the code | a driver; `CODEADDR` is mandatory |
| `LIB` | | | not a program: a [library](build-system.md#libraries) for others |

`ROM_POPOLON` uses the 16-bit mapper mode of the Game and Developer editions of the
cartridge, up to 16 MB. For a ROM up to 2 MB, use `ROM_KONAMI_SCC`, which works on
every edition.

Short names: `ROM` = `ROM_32K`, `ROM_K4` = `ROM_KONAMI`, `ROM_K5` =
`ROM_KONAMI_SCC`, `DOS` = `DOS1`, `BOOT` = `DOS0`, `BIN` and `BAS` =
`BIN_DISK`, `USR` = `BIN_USR`, `DRIVER` = `RAW`.

In a 48 or 64 KB ROM, the main program goes in pages 1 and 2. The others take
the sources `NAME_p0.c` and `NAME_p3.c`, linked at their addresses. To read
them the program must select the cartridge in that page
(`Sys_SetPageSlot()`). Page 3 also holds the variables, the stack and the
system area, so its data must be read with care, usually by an inter-slot read.

## Choosing a format

* **Fits in 32 KB?** `ROM_32K`: simplest, and it works everywhere.
* **More data, common cartridges**: `ROM_ASCII8` (fine-grained) or
  `ROM_ASCII16` (large blocks).
* **SCC music**: `ROM_KONAMI_SCC`, on a cartridge that has the chip.
* **Needs files**: `DOS1`, compatible with every disk drive; `DOS2` for
  directories and handles.
* **Boots from a floppy with no system**: `DOS0`.

## Boot

The startup code (`crt0`) of a ROM:

1. keeps the cartridge slot (`g_ROMSlotID`) and checks the machine
   (`CHECKVERSION`); on an older one it shows a message, and C continues anyway;
2. skips the ROM if the user holds `SKIPKEY` (`SKIPBOOT = SKIP_ALL`);
3. waits for the disk system with `DELAYBOOT = 1`;
4. sets the stack at the top of free memory and the heap after the variables;
5. selects the cartridge in page 2 (and 0 in the `_ISR` formats);
6. sets up the mapper, copies `.data` and clears `.bss`;
7. enables interrupts and calls `main()`. Returning from it resets the machine.

An MSX-DOS program receives `main(int argc, char** argv)` with
`DOSARGS = 1` and leaves with `DOS_Exit0()` (MSX-DOS 1), `DOS_Exit()`
(MSX-DOS 2) or `BIOS_Exit()`.

## RAM

With the variables at 0xC000 there are **13,184 bytes** up to 0xF380, shared by:

```
0xC000  .data and .bss   your variables and those of the modules
        heap             grows up     Mem_HeapAlloc(), Mem_DynamicAlloc()
        ...
        stack            grows down from HIMEM
0xF380  system variables
```

* With a disk drive, HIMEM is lower: about 0xDE79 in one observed
  configuration. The linker does not know this, and only checks 0xF380. A game
  with `DELAYBOOT = 1` must keep well below it. Holding SHIFT at boot usually
  disables the drive.
* Check the use in `build/NAME.map`, and in the program with
  `Mem_GetHeapSize()`, the space between the heap and the stack.
* Large arrays should be global, not on the stack.
* `const` keeps a table in the ROM. Without it, it costs RAM too.
* `RAMADDR` moves the variables.

## Interrupts

The VDP interrupts the CPU at each frame (V-blank) and optionally at a line
(H-blank, MSX2). There are two ways to handle it.

### BIOS hooks (the default)

```c
BIOS_SetHookCallback(H_TIMI, VBlankHook);   // each V-blank, after the BIOS checks it
VDP_EnableVBlank(TRUE);
...
BIOS_ClearHook(H_TIMI);                     // before leaving
```

The BIOS keeps scanning the keyboard and updating its clock, which takes a
variable time. `H_KEYI` is called for every interrupt, and serves the line one.

### Your own interrupt routine

With the `_ISR` and NEO formats, or `RAMISR`, the crt0 routine calls your
functions directly, without the BIOS:

| `ISR` | You write |
|---|---|
| `VBLANK` | `void VDP_InterruptHandler()` |
| `VHBLANK` | `VDP_InterruptHandler()` and `VDP_HBlankHandler()` |
| `V9990` | `V9_InterruptVBlank()`, `V9_InterruptHBlank()`, `V9_InterruptCommand()` |
| `ALL` | `VDP_InterruptHandler()`, for every interrupt; it must find the source |

`game/state` already defines `VDP_InterruptHandler()`: use
`Game_SetVSyncCallback()` with it.

| `RAMISR` | The routine is |
|---|---|
| `RAMISR_NONE` | that of the BIOS, or of the `_ISR` ROM |
| `RAMISR_PAGE0` | copied to RAM, which replaces the BIOS in page 0 |
| `RAMISR_SEGMENT0` | the same, plus nearly 16 KB of a segment copied to page 0, from the `NAME_p0.c` source (mapped ROMs) |
| `RAMISR_PAGE3` | in page 3 with interrupt mode 2; variables start at 0xC1C4 |

`RAMISR_PAGE0` and `RAMISR_SEGMENT0` need 64 KB of RAM. When the BIOS is not in
page 0, **do not call BIOS routines directly**; the engine's direct modules
(`vdp`, `input`, `psg`) go on working.

### Rules for an interrupt function

* Keep it short: send the sound registers, increment a counter.
* Do not access the VRAM, nor call `VDP_CommandWait()` there, unless the main
  program protects its own accesses. The library default
  (`VDP_ISR_SAFE_DEFAULT`) protects only register writes;
  `VDP_ISR_SAFE_ALL` protects everything and is slower.
* Restore what you change: the segment of a bank, the status register R#15
  (back to 0).
* A raw assembly hook must preserve AF, BC, DE, HL, IX and IY.
* Do not re-enable interrupts inside it.

## ROM mappers

A mapped ROM is divided into numbered *segments*. The Z80 sees some of them at a
time through *banks* at fixed addresses:

| Mapper | Bank 0 | 1 | 2 | 3 |
|---|---|---|---|---|
| ASCII-8, Konami, Konami SCC, Yamanooto, Popolon | 0x4000 | 0x6000 | 0x8000 | 0xA000 |
| ASCII-16, ASCII16-X | 0x4000 | 0x8000 | | |
| NEO-16 | 0x0000 | 0x4000 | 0x8000 | |

NEO-8 has six, from 0x0000 to 0xA000. Bank 0 of Konami (without SCC) is fixed on
segment 0.

At boot the first segments are in place (0 to 3, or 0 and 1), and hold the main
program: at most 32 KB. The remaining segments are yours.

```make
TARGET   = ROM_ASCII8
ROMSIZE  = 128        # KB
MAINSEGS = 3          # the main program is limited to segments 0-2 ...
RAWFILES = 5:content/tiles.plt
```

```c
#include "rom_mapper.h"

#define LEVEL_BANK	3			// 0xA000-0xBFFF

extern const u8 g_Level1[];		// in mygame_s4_b3.c

void LoadLevel(u8 segment, const u8* data)
{
	u8 prev = GET_BANK_SEGMENT(LEVEL_BANK);
	SET_BANK_SEGMENT(LEVEL_BANK, segment);
	Mem_Copy(data, g_LevelMap, sizeof(g_LevelMap));
	SET_BANK_SEGMENT(LEVEL_BANK, prev);
}

LoadLevel(4, g_Level1);
```

* **Reserve the bank you switch.** The linker fills all banks with the main
  program. `MAINSEGS = 3` leaves bank 3 free in ASCII-8; `MAINSEGS = 1` leaves
  bank 1 free in ASCII-16. Without it, a program that grows is one day running
  in the bank being switched, and crashes.
* **Code in a segment** works the same way: a macro selects the segment, calls
  the function and restores the previous one. That code may call the main
  program, but not another segment of the same bank. The example is `s_mapper`.
* The compiler does not check that the segment is selected. Keep the number
  next to the name.
* An interrupt that changes a bank must restore it.
* The source name gives the place: `NAME_s4_b3.c` is segment 4, bank 3.
  `SEGMENTS` changes the base (`segment/mygame`). The segments of a main
  program (0 up to `MAINSEGS`) must not have a source.

Suggested use, ASCII-8, 128 KB: segments 0–2 for the program, 3–5 for
graphics, 6–8 for levels, 9 up for music, all through bank 3.

## Libraries

The SDK (`build/msxgl` or `PREFIX/lib/msxgl`) has no engine sources:

```
include/        headers, fonts and tables
config/         msxgl_config.h, the options the libraries were built with
lib/<machine>/  the libraries
crt0/           startup sources; each project assembles its own
target/         program formats
msxgl.mk        project rules
dos/            MSX-DOS files for the disks
templates/      template, template_msx2
```

The engine is compiled once for each case in which its code differs:

| Library | Contents |
|---|---|
| `libmsxgl.a` | modules that are the same in every format |
| `libmsxgl-<class>.a` | the 7 modules that depend on the format: `bios`, `dos`, `game/state`, `input_manager`, `tool/file`, `tool/reg`, `vgm/vgm_player`. Classes: `rom`, `romisr`, `bin`, `dos0`, `dos1`, `dos2` |
| `libmsxgl-<module>.a` | modules with the same functions as another, such as `input` and `keyboard`; linked when they are in `MODULES` |
| `libmsxgl-<module>-sign.a` | `clock`, `device/pac` and `tool/disk_save`, when `APPSIGN = 1` |

| `MACHINE` | Library |
|---|---|
| `1` | `1` |
| `12` | `12` |
| `2`, `2K` | `2` |
| `122P` | `122P` |
| `2P`, `22P`, `TR`, `0`, `2PP`, `TRP`, `3` | `2P` |

The linker takes from them only what the program uses.
