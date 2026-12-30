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
| `-mode sc2` to `sc12`, `gm2i` | the data of a screen mode, [below](#full-images) |
| `-mode sprt` | 8×8 patterns, for sprites and tiles |
| `-bpc 1\|2\|4\|8\|16` | bits per pixel in `bmp` |
| `-color p1\|p2\|p4\|p6\|rgb8\|rgb16\|yjk\|yjkp\|yuv\|yuvp` | the format of the pixels, in place of `-bpc` |
| `-trans 0xRRGGBB` | transparent color |
| `-pal msx1\|msx2\|input n c...\|custom` | palette; `custom` makes it from the image |
| `-compress format`, `-split n` | packs the tables, and cuts them ([below](#packed-and-cut-data)) |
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
bottom right), ready for `VDP_LoadSpritePattern()`.

### Full images

`-mode` takes a screen; `-pos` and `-size` are the area of the image:

| Mode | Tables | Contents |
|---|---|---|
| `sc2`, `sc4` (`gm2`) | `_Names`, `_Patterns`, `_Colors` | 8×8 tiles without repetition, two colors in each line of 8 pixels |
| `gm2i` | `_Names`, `_pattern1`, `_color1`, `_pattern2`, `_color2` | SCREEN 2 in two frames to show in turn: their colors mix (it flickers) |
| `sc3` (`mc`) | `_Names`, `_Patterns` | blocks of 4×4 pixels |
| `sc5`, `sc7` | one | 16 colors |
| `sc6` | one | 4 colors; needs `-pal input` or `custom` |
| `sc8` | one | 256 fixed colors |
| `sc12`, and `sc10` with a palette | one | YJK: 4 pixels share their hue |

For the V9990, `-color` has `p2`, `p4`, `p6` (64 colors), `rgb8`, `rgb16`, `yjk`,
`yjkp`, `yuv` and `yuvp`.

In SCREEN 2, the lines with more than two colors take the best two, and the tool
says how many there are. A full screen has more than 256 tiles in general:
`-tiles3banks` gives each third of the screen its patterns and its colors
(`_Patterns0` to `_Patterns2`). `-offset n` is the number of the first tile, and
`-tilesunique` keeps the repeated tiles.

`-pal custom` also writes `_palette`, for `VDP_SetPalette()`:

| Option | Meaning |
|---|---|
| `-pal16` | the table has the color 0 too: the default of `VDP_USE_PALETTE16` on MSX2 |
| `-paloff n`, `-palcount n` | first color and number of colors; the others are free for the sprites |
| `-pal24` | 5 bits for each component, for `V9_SetPalette()` |

If the image has no more colors than the palette, they are all there; otherwise,
the ones that change it the least. The color 0 is the transparent one (`-trans`).
There is no dithering: draw it in the image.

### Packed and cut data

`-compress` takes a format of `msxzip` ([Compression](#compression)). `-split n`
cuts each table into `name_0`, `name_1`..., of at most `n` bytes *once packed*
(`16K` is a segment), always between two lines or two tiles. A name that ends in
`.bin` writes only the bytes, one file for each table, for `RAWFILES`; `-tabdef`
adds a `_def.h` with `NAME_SIZE`, `NAME_FROM` (the position of the part in the
unpacked data) and `NAME_UNPACKED`.

```sh
msximg sunset.png -out build/sc12.bin -name sc12 -mode sc12 -compress zx0 -split 16K -tabdef
```

```c
ZX0_UnpackToVRAM_128K(part1, SC12_1_FROM, 0);
```

`projects/samples/s_image.mk` has the complete rules.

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

| Module | Format | Packer |
|---|---|---|
| `compress` | RLEp: default value, repeated bytes, pairs, raw data | `msxzip -rlep` |
| `compress/rle0` | RLE0: runs of zeros and raw data; the fastest | `msxzip -rle0` |
| `compress/rle4` | RLE4: runs of 4-bit values, for 16-colour images | `msxzip -rle4` |
| `compress/rle8` | RLE8: runs of bytes | `msxzip -rle8` |
| `compress/rleb` | RLEb: runs of bits, for 1-bit graphics (fonts, masks); other data get larger | `msxzip -rleb` |
| `compress/pletter` | Pletter; up to 64 KB | `msxzip -pletter` |
| `compress/bitbuster`, `compress/bitbuster2` | Bitbuster 1.2 and 2 | `msxzip -bitbuster`, `-bitbuster2` |
| `compress/lz48` | LZ48 | `msxzip -lz48` |
| `compress/zx0` | ZX0; in general the smallest data | `msxzip -zx0` |

Each format has the same functions (`ZX0_`, `RLEp_`, `Pletter_`...):

| Function | To |
|---|---|
| `ZX0_UnpackToRAM(source, dest)` | RAM |
| `ZX0_UnpackToVRAM_16K(source, dest)` | the first 16 KB of VRAM, on every machine |
| `ZX0_UnpackToVRAM_128K(source, destLow, destHigh)` | the 128 KB of VRAM; not in programs that run on MSX1 |
| `ZX0_UnpackToVRAM(...)` | one of the two, chosen by `COMPRESS_VRAM_ADDR` |

`msxzip` packs all of them, so the data can come out of `make`. The data of the
packers of the authors of each format work too.

```sh
msxzip -zx0 level.bin -o level.zx0
msxzip -rlep level.bin -o level.rlep -def auto
msxzip -rle4 image.bin -o image.rl4
```

The result is unpacked and compared before it is written. ZX0 looks for the best
data: a few seconds for each 16 KB; `-quick` looks less far, for larger data.
`-incsize` writes the size before the Pletter data, which the unpacker does not
read.

The RLE data end with a 0, which the unpackers need. For RLEp, `-def` gives the
default value (`auto` looks for the best one), `-nodef` goes with
`COMPRESS_USE_RLEP_DEFAULT=FALSE`, `-nozero` with `COMPRESS_USE_RLEP_FIXSIZE=TRUE`
(RAM only) and `-mask` with `COMPRESS_USE_RLEP_MASK=TRUE`. This last option reads
the data of the RLEp of MSXzip 1.6, whose type 2 chunks are different: 6 bytes
from 2 values. Both sides must use the same type.

The options of the VRAM functions, in `msxgl_config.h`:

| Option | Values |
|---|---|
| `COMPRESS_VRAM_ADDR` | `VDP_VRAM_ADDR_14` (default) or `VDP_VRAM_ADDR_17`: parameters of `*_UnpackToVRAM` |
| `COMPRESS_DI_MODE` | interrupts disabled while the VRAM address is set (`COMPRESS_DI_LOOP`, default), during the whole function (`_FULL`) or never (`_NONE`, if the interrupt handler does not use the VDP) |
| `COMPRESS_WRITE_MODE` | `COMPRESS_WRITE_SAFE` (default) or `_QUICK`, for a disabled display |

On MSX1, Pletter and Bitbuster have their own options instead of the last two:
`PLETTER_DI_MODE`, `PLETTER_WRITE_MODE` and `BITBUSTER_WRITE_MODE`. With the
default modes, an interrupt handler that accesses the VRAM or R#14 needs
`COMPRESS_DI_FULL`.

Unpacking to VRAM is slower for the formats that copy data already unpacked (all
but the RLE ones), and takes several frames: do it with the display off, or in a
page that is not shown.

`msxi` unpacks cropped or RLE bitmaps to the VRAM.

## Videos: msximg -mode mgv

A video is a set of images of 256 or 512 pixels in width (up to 212 lines): one
below the other in a PNG (`-size` and `-num`), or in files with a number.
`msximg` makes one palette for all of them and encodes the differences between
the frames:

```sh
ffmpeg -i in.mp4 -vf scale=256:144,fps=10 frames/%04d.png
msximg frames/%04d.png -out build/intro.bin -mode mgv -pal custom -pal16 -frameskip 6
```

| Option | Meaning |
|---|---|
| `-color` | `p4` (SCREEN 5 and 7, default), `p2` (6), `rgb8` (8), `yjkp` (10), `yjk` (12) |
| `-frameskip n`, `-freq` | frames of the screen for one of the video (1 to 15, default 6), of 60 (default) or 50 Hz |
| `-double` | for the double buffer of the player: no tearing, larger data |
| `-loop` | go back to the first frame at the end |
| `-seg` | size of the segments: `16K` (default), `8K` or `0` (only one) |
| `-load n` | part of the time that the decoder can use, in % (default 85). The interrupts are not counted. When a frame needs more, `msximg` tells it: use fewer lines or a larger `-frameskip` |
| `-head` | `full` (default), `short` or `none` (with `MGV_HAS_HEADER=FALSE`) |

The player (`mgv/mgv_player`, MSX2) has its format in options of
`msxgl_config.h`, which need `LIBSRC` to be changed: `MGV_USE_DOUBLE_BUFFER`,
`MGV_FORMAT_WIDTH`, `MGV_FORMAT_BPP` and `MGV_FORMAT_POS_Y` (first line on the
screen). By default: single buffer, SCREEN 5. `MGV_Decode` goes in the main loop
and `MGV_VBlankHandler` in the interrupt hook, with the segment of the video
visible; the event callback changes the segment:

```c
void VideoEvent(u8 event)
{
	if (event == MGV_CMD_END_SEGMENT)
	{
		SET_BANK_SEGMENT(1, GET_BANK_SEGMENT(1) + 1);
		MGV_Jump((const u8*)0x8000);
	}
}
```

`s_video` is the complete example, and `engine/src/mgv/mgv.txt` has the format.
The videos of the old `mglv` module must be made again.

## Cinematics: mgc

A cinematic is a table of commands: it changes the screen, loads tiles and
sprites, writes texts, fades the palette, plays a music and videos, and waits.
The data are listed in a table of assets, each one with its segment:

```c
const MGC_Asset g_Assets[] =
{
	{ MGC_ASSET_LOC_ABSOLUTE | MGC_ASSET_TYPE_TEXT, 0, (const u8*)g_Text, 0 },
	{ MGC_ASSET_LOC_ABSOLUTE | MGC_ASSET_TYPE_MOVIE, INTRO_BIN_SEG, (const u8*)0xA000, 0 },
};
const MGC_Header g_Header = MGC_HEADER(MGC_OPTION_LOOP, numberof(g_Assets));
const u8 g_Commands[] =
{
	MGC_OP_PRINT_TXT_SEQ, 0, 4,			// One character each 4 frames
	MGC_OP_WAIT_ALL_TASK,
	MGC_OP_SCR_MODE, VDP_MODE_SCREEN5,
	MGC_OP_MOVIE_PLAY, 1,
	MGC_OP_WAIT_TASK, MGC_TASK_MOVIE_PLAY,
	MGC_OP_END
};
```

`MGC_InitializeEx(&g_Header, g_Assets, g_Commands)` starts it. `MGC_Update` is
called once per frame and `MGC_InterruptHandler` in the interrupt hook. The
module works with any mapper and any music player: the program gives it a
function that changes the segment of the data (`MGC_SetSegmentCallback`) and the
functions of the player (`MGC_SetAudio`). `s_cine` is the complete example; the
commands are in `mgc/mgc_player.h` and the rules in `engine/src/mgc/mgc.txt`.

With `LIBSRC`, leave out what the cinematic does not use: `MGC_USE_TILE`,
`MGC_USE_SPRITE`, `MGC_USE_PRINT`, `MGC_USE_PALETTE`, `MGC_USE_AUDIO` and
`MGC_USE_MOVIE`. `MGC_COMPRESS` is the format of the compressed assets
(`MGC_COMPRESS_PLETTER` by default; `_BITBUSTER`, `_ZX0` or `_NONE`),
`MGC_TASK_MAX` and `MGC_CALL_MAX` the limits of tasks and nested calls.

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
