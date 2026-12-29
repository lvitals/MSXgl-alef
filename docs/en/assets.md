# Assets

*[Português](../pt-BR/assets.md)* · [Index](README.md)

Data become C headers or raw files inside the program. Keep the originals (PNG,
songs, texts) in a directory such as `datasrc/` and the results in `content/`,
with Make rules between them.

## Images: msximg

`msximg` cuts blocks out of a PNG and writes a C table:

```sh
msximg sprites.png -out content/tiles.h -name g_Tiles -mode sprt \
       -pos 0 0 -size 8 8 -num 32 3 -l i8 0 0 1 1 0xFFFFFF
```

| Option | Meaning |
|---|---|
| `-out file`, `-name table` | the header and the table |
| `-pos x y` | first block, in pixels |
| `-size x y`, `-num x y` | size and number of blocks |
| `-gap x y` | space between blocks |
| `-mode bmp` | pixels, for bitmap modes (default) |
| `-mode sprt` | 8×8 patterns, for sprites and tiles |
| `-bpc 1\|2\|4\|8\|16` | bits per pixel in `bmp` |
| `-trans 0xRRGGBB` | transparent color |
| `-pal msx1\|msx2\|input n c...` | palette for 2 and 4 bits |
| `-l i8\|i16\|e8\|e16 x y nx ny colors...` | a layer in `sprt`: the points of these colors (`i`), or of the others (`e`) |
| `-copy [file]`, `-nodate`, `-notitle` | header comments; `-nodate` keeps the output stable |

A sprite with several colors has one `-l` per layer:

```sh
msximg data.png -out hero.h -name g_Hero -mode sprt -pos 0 128 -size 16 16 -num 13 1 \
       -trans 0xFF00FF -nodate \
       -l i16 0 0 1 1 0x311433 \
       -l i16 0 0 1 1 0xFDF3F1 0xBAD6D2 \
       -l i16 0 0 1 1 0xEB8929 0xC0524B
```

`i16` layers come in the order of the VDP (top left, bottom left, top right,
bottom right), ready for `VDP_LoadSpritePattern()`. `msximg` neither compresses
nor computes an optimized palette. SCREEN 2 colors per line must come from
another tool or be written by hand.

In the Makefile, *after* the `include`:

```make
content/hero.h: datasrc/data.png
	$(MSXBIN)msximg datasrc/data.png -out $@ -name g_Hero ... -nodate
$(PROG): content/hero.h
```

`projects/samples/Makefile` has complete rules under `make content`.

## Fonts

A font is a table with a 4-byte header: data size, character size, first and
last character. There are about 50 in `engine/content/font/`, for tiles and
bitmaps, including Japanese, Cyrillic, Arabic, Korean and European MSX sets:

```c
#include "font/font_mgl_sample8.h"
```

The five `font_notjam_*8.h` are 8×8 fonts by Not Jam, under the CC0 license.
`font_notjam_crooked8.h` has a block in place of `&`, `'` and `` ` ``.

## Data in the ROM

Declare data `const`: without it they go to `.data`, which takes ROM *and* RAM.

```c
const u8 g_Level1[32 * 24] = { ... };
```

A binary file goes in with `INCLUDE_BIN(label, "file.bin")`, which declares
`label` as its first byte. In a mapped ROM use one of these:

**Segment sources.** `NAME_s<segment>_b<bank>.c` is compiled into that segment
and seen at the address of that bank:

```c
// mygame_s4_b3.c: segment 4, seen in bank 3 (0xA000 with ASCII-8)
#include "msxgl.h"
const u8 g_Level1[32 * 24] = { ... };
```

**Raw files.** `RAWFILES` puts files in segments, and generates the positions
in `NAME_rawdef.h`:

```make
RAWFILES = 5:content/tiles.plt 5:content/intro.plt 6:content/song.akg
```

```c
#include "mygame_rawdef.h"
SET_BANK_SEGMENT(3, TILES_PLT_SEG);
const u8* data = (const u8*)(0xA000 + TILES_PLT_REL);   // TILES_PLT_SIZE bytes
```

A file larger than a segment continues into the next ones: change the segment
while reading it. The definitions are only rebuilt with the Makefile, so after
changing the size of a raw file, run `make clean`.

## Compression

| Module | Function | To |
|---|---|---|
| `compress` | `RLEp_UnpackToRAM` | RAM; the simplest |
| `compress/pletter` | `Pletter_UnpackToRAM`, `Pletter_UnpackToVRAM` | RAM, VRAM |
| `compress/bitbuster` | `Bitbuster_UnpackToRAM`, `Bitbuster_UnpackToVRAM` | RAM, VRAM |
| `compress/bitbuster2` | `Bitbuster2_UnpackToRAM` | RAM |
| `compress/lz48` | `LZ48_UnpackToRAM` | RAM |
| `compress/zx0` | `ZX0_UnpackToRAM` | RAM; in general the smallest data |
| `tool/zx0_vram` | ZX0 | VRAM |

The unpackers are here; the packers are the usual tools of each format, run on
your computer. The VRAM versions of Pletter and Bitbuster reach only the first
16 KB. Unpack while the display is off: it takes several frames.

`msxi` unpacks cropped or RLE bitmaps to the VRAM, and `mglv` plays videos.

## Localization: msxloc

Write the texts in UTF-8, one section per language:

```ini
[en]
Title = "MY GAME"
Start = "Press space"

[pt]
Title = "MEU JOGO"
Start = "Aperte espaço"
```

```make
MODULES   = system bios vdp print input memory localize
LOCFILES  = datasrc/text.ini
LOCOUTPUT = content/text.h
LOCSTRUCT = g_LocData
```

```c
#include "localize.h"
#include "content/text.h"

Loc_Initialize(g_LocData, TEXT_MAX);
Loc_SetLanguage(LANG_PT);
Print_DrawText(Loc_GetText(TEXT_TITLE));
```

`msxloc` converts the text to the MSX character set of the language, so load a
matching font (for example `font_bios_latin.h`). A character without an
equivalent becomes 0x1C. In the `.ini`, `@Offset` shifts the codes and
`@Charset` lists the characters of a custom font. `LOCSPLIT = 1` separates the
numbers into a `_def.h` file, which lets the texts live in a ROM segment.

The language of the BIOS keyboard (`Sys_GetBIOSInfo()` and the byte after it)
is a good default; still offer a choice in the menu.

## Disk files

```make
TARGET    = DOS1
DISKFILES = content/IMAGE.SC8 content/PALETTE.SC8
DISKSIZE  = 720K
```

`msxdsk` stores them with 8.3 names, next to the program and MSX-DOS. Read
them with `dos`: FCB functions with MSX-DOS 1, handles with MSX-DOS 2.
