# Graphics

*[Português](../pt-BR/graphics.md)* · [Index](README.md)

## Screen modes

| BASIC | Constant | Size | Colors | Sprites | Machine |
|---|---|---|---|---|---|
| SCREEN 0 | `VDP_MODE_SCREEN0` | 40×24 text | 2 | none | MSX1 |
| SCREEN 1 | `VDP_MODE_SCREEN1` | 32×24 tiles | 2 per group of 8 tiles | mode 1 | MSX1 |
| SCREEN 2 | `VDP_MODE_SCREEN2` | 32×24 tiles, 256 per third | 2 per tile line | mode 1 | MSX1 |
| SCREEN 3 | `VDP_MODE_SCREEN3` | 64×48 blocks | 16 | mode 1 | MSX1 |
| SCREEN 0, 80 columns | `VDP_MODE_SCREEN0_W80` | 80 columns | 2, and 2 blinking | none | MSX2 |
| SCREEN 4 | `VDP_MODE_SCREEN4` | as SCREEN 2 | 2 per tile line | mode 2 | MSX2 |
| SCREEN 5 | `VDP_MODE_SCREEN5` | 256×212 bitmap | 16 of 512 | mode 2 | MSX2 |
| SCREEN 6 | `VDP_MODE_SCREEN6` | 512×212 bitmap | 4 of 512 | mode 2 | MSX2 |
| SCREEN 7 | `VDP_MODE_SCREEN7` | 512×212 bitmap | 16 of 512 | mode 2 | MSX2 |
| SCREEN 8 | `VDP_MODE_SCREEN8` | 256×212 bitmap | 256 | mode 2 | MSX2 |
| SCREEN 10, 11, 12 | `VDP_MODE_SCREEN10`... | 256×212 bitmap | YJK | mode 2 | MSX2+ |

Most action games use SCREEN 2 (MSX1) or SCREEN 4 or 5 (MSX2). Tiles change a
whole screen with 768 bytes. A bitmap needs 27 KB per SCREEN 5 page but
draws with the VDP commands.

## Changing the screen without garbage

`VDP_SetMode()` turns the display on at once, and shows the old contents of the
VRAM in the new mode. `VDP_SetModeHidden()` leaves it off:

```c
VDP_SetModeHidden(VDP_MODE_SCREEN2);
VDP_SetColor(COLOR_BLACK);          // the border is visible already
VDP_ClearVRAM();
/* load patterns, colors, layout, sprites */
VDP_EnableDisplay(TRUE);
```

Calling `VDP_EnableDisplay(FALSE)` *before* `VDP_SetMode()` does not help: the
mode change turns the display on again.

## Video memory

The Z80 cannot address the VRAM; it goes through the VDP:

| Function | Use |
|---|---|
| `VDP_WriteVRAM(src, low, high, n)` | RAM or ROM to VRAM |
| `VDP_ReadVRAM(low, high, dst, n)` | VRAM to RAM |
| `VDP_FillVRAM(value, low, high, n)` | fill |
| `VDP_Poke(value, low, high)`, `VDP_Peek(low, high)` | one byte |
| `..._16K(...)` | the same with a 14-bit address, faster |

`low` is the 16-bit address and `high` the 17th bit (0 for the first 64 KB; the
MSX1 ignores it). The current tables are in variables such as
`g_ScreenLayoutLow`, `g_ScreenPatternLow`, `g_ScreenColorLow` and
`g_SpriteAttributeLow`, each with its `...High`.

`VDP_SetLayoutTable()`, `VDP_SetPatternTable()`, `VDP_SetColorTable()`,
`VDP_SetSpritePatternTable()` and `VDP_SetSpriteAttributeTable()` move them,
within the alignments the VDP requires for each. Defaults are the
`VDP_G1_ADDR_*`, `VDP_G2_ADDR_*`... constants of `vdp.h`.

## Tiles (SCREEN 1, 2 and 4)

* **Patterns**: the drawing of each tile, 8 bytes, one bit per pixel.
* **Colors**: in SCREEN 2 and 4, 8 bytes per tile: foreground and background of
  each line. In SCREEN 1, one byte for 8 tiles.
* **Layout** (name table): 768 bytes, the tile number of each cell.

```c
VDP_LoadPattern_GM2(g_Patterns, 94, 0);     // 94 tiles from number 0, in the 3 thirds
VDP_LoadColor_GM2(g_Colors, 94, 0);
VDP_WriteLayout_GM2(g_Map, 0, 0, 32, 24);   // a rectangle of the map
VDP_FillLayout_GM2(0, 0, 22, 32, 2);        // clears two lines
VDP_Poke_GM2(x, y, tile);                   // one cell
```

SCREEN 2 and 4 are three independent thirds of 8 lines, each with 256 tiles.
`VDP_LoadBankPattern_GM2()` and `VDP_LoadBankColor_GM2()` load one third, for up
to 768 different tiles on a screen. During the game change only the cells that
change: a whole layout does not always fit in a V-blank.

## Sprites

32 sprites, of 8×8 or 16×16 pixels, optionally doubled in size:

```c
VDP_SetSpriteFlag(VDP_SPRITE_SIZE_16);
VDP_LoadSpritePattern(g_Shapes, 0, 4 * SHAPE_NUM);  // a 16x16 shape is 4 patterns
```

| | Mode 1 (SCREEN 1–3) | Mode 2 (SCREEN 4–12) |
|---|---|---|
| sprites per line | 4 | 8 |
| color | one per sprite | one per line of the sprite |
| set | `VDP_SetSpriteSM1(id, x, y, shape, color)` | `VDP_SetSpriteExUniColor(...)`, `VDP_SetSpriteExMultiColor(...)` |
| end of the list (Y) | 208 (`VDP_SPRITE_DISABLE_SM1`) | 216 (`VDP_SPRITE_DISABLE_SM2`) |

* In 16×16, shape numbers are multiples of 4.
* `VDP_SetSpritePosition()`, `VDP_SetSpritePattern()` change one attribute.
* `VDP_GetSpritePositionX()`, `VDP_GetSpritePositionY()`, `VDP_GetSpritePattern()`
  and, in mode 1, `VDP_GetSpriteColorSM1()` read it back from the VRAM. A copy in
  RAM is faster.
* `VDP_DisableSpritesFrom(n)` ends the list at `n`; `VDP_HideSprite(n)` hides
  only one.
* The VDP displays a sprite one line below its Y.
* The sprites beyond the limit of a line disappear. The lower numbers win.
  Rotating the order at each frame makes them blink instead of vanish.
* More colors come from overlapping layers. In mode 2, the CC flag
  (`VDP_SPRITE_CC`) combines the colors of overlapping sprites.

### A shadow table: all the sprites at once

Updating sprite by sprite takes long and can be visible halfway. Prepare the
whole table in RAM, and send it in one block just after the V-blank:

```c
VDP_Sprite g_SAT[32];                   // Y, X, Pattern, Color

// during the frame
g_SAT[0].X = x;
g_SAT[0].Y = y;
g_SAT[count].Y = VDP_SPRITE_DISABLE_SM1;

// right after the V-blank
VDP_WriteVRAM((const u8*)g_SAT, g_SpriteAttributeLow, g_SpriteAttributeHigh,
	(count + 1) * sizeof(VDP_Sprite));
```

The complete table is 128 bytes. In mode 2 the colors are in a separate table
of 16 bytes per sprite: set those that do not change before the loop.
`Pawn_PrepareDraw()` and `Pawn_CommitDraw()` apply this method to a character.

### Sprite effects

`sprite_fx` flips, rotates, crops and masks shapes in RAM:
`SpriteFX_FlipHorizontal16(src, dest)` and similar. Computing mirrored shapes
while loading saves ROM; doing it during the game costs time.

## Colors and palette

`VDP_SetColor(c)` sets the border. The 16 MSX1 colors are `COLOR_BLACK`,
`COLOR_WHITE`, `COLOR_LIGHT_RED`... Color 0 is transparent. On MSX2 there are
16 entries out of 512 colors, 3 bits per component:

```c
VDP_SetPaletteEntry(1, RGB16(7, 3, 3));
VDP_SetPalette(g_Palette);              // 2 bytes per entry
```

A fade is the same palette with its components reduced a step every few frames.
`RGB8(r, g, b)` makes a SCREEN 8 color.

## Scrolling

The `scroll` module moves a window over a map larger than the screen, in the
tile modes. The options `SCROLL_SRC_*` give the map size, `SCROLL_DST_*` the
window. On MSX2 the horizontal movement is by pixel, with register R#18 changed
between two line interrupts and sprites masking the edges. The vertical
movement is by tile. On MSX1 both are by tile.

```c
u8 firstFree = Scroll_Initialize((u16)g_Map);   // the first sprites are the masks

// each frame, in RAM
Scroll_SetOffsetH(speed);
g_SAT[firstFree].X = playerX + (g_Scroll_OffsetX & 7);  // compensates the fine offset
Scroll_PrepareSAT(g_SAT);

// after the V-blank
WaitVBlank();
Scroll_UpdateWithSAT(g_SAT, firstFree + 2);     // the sprites, then the layout
```

* Compensate only X. The fine adjustment is not applied vertically.
* `Scroll_Update()` alone does everything after the V-blank, for a program
  without a shadow table.
* The fine movement needs a hook on `H_KEYI` that calls
  `Scroll_HBlankAdjust()`. Copy it from `s_scroll`: it saves every register and
  selects the status register back.
* The layout is written ahead of the beam: about 2.5 lines per row of tiles
  against 8 for the display. Start it in the V-blank.

Alternatives: `VDP_SetVerticalOffset()` scrolls vertically by hardware on
MSX2; `VDP_SetHorizontalOffset()` horizontally on MSX2+.

## Bitmap modes: VDP commands

On MSX2 the VDP copies and fills rectangles while the CPU goes on:

| Function | Operation |
|---|---|
| `VDP_CommandHMMV(dx, dy, nx, ny, color)` | fast fill |
| `VDP_CommandHMMM(sx, sy, dx, dy, nx, ny)` | fast VRAM copy, no transparency |
| `VDP_CommandLMMM(..., op)` | VRAM copy with an operation; `VDP_OP_TIMP` skips color 0 |
| `VDP_CommandHMMC(addr, dx, dy, nx, ny)` | fast copy from RAM |
| `VDP_CommandLMMC(addr, ..., op)` | copy from RAM with an operation, one byte per pixel |
| `VDP_CommandLINE(...)`, `PSET`, `POINT`, `SRCH` | lines, points, search |
| `VDP_CommandWait()` | waits for the end of the current command |

The fast commands work on whole bytes: in SCREEN 5 and 7, even X and width. In
SCREEN 6, multiples of 4. A new command waits for the previous one. `draw` adds
lines, boxes and circles.

### Double buffer

Erasing and redrawing on the visible page flickers. Draw on the hidden page and
swap:

```c
void Frame(u16 x, u16 y)
{
	u16 top = g_DrawPage ? 256 : 0;				// 256 lines per page in SCREEN 5

	VDP_CommandHMMV(0, top, 256, 212, 0x11);	// clear the hidden page
	VDP_CommandLMMM(0, 512, x, top + y, 16, 16, VDP_OP_TIMP);
	VDP_CommandWait();							// the last command must end first

	WaitVBlank();
	VDP_SetPage(g_DrawPage);					// show it
	g_DrawPage ^= 1;
}
```

Clearing a whole page takes several frames. A game saves the background under
each object and restores only that; each page needs its own copy, since the
two pages show different moments. `s_swsprt` does this. SCREEN 5 and 6 have
four pages with 128 KB of VRAM, SCREEN 7 and 8 have two.

For tiles in a bitmap mode, `tile` keeps a set in a VRAM page and copies it with
VDP commands: `s_swtile`.

## Text

```c
Print_SetTextFont(g_Font_MGL_Sample8, 1);     // tile modes: loaded as patterns from 1
Print_SetBitmapFont(g_Font_MGL_Sample6);      // bitmap modes
Print_SetColor(COLOR_WHITE, COLOR_BLACK);
Print_DrawTextAt(10, 5, "SCORE");
Print_DrawIntAt(16, 5, g_Score);
Print_DrawFormat("%i x %4x %s", 12, 0x1234, "ok");
```

Positions are in characters in the tile modes, in pixels in the bitmap ones.
`Print_DrawFormat()` accepts `%i %d %u %x %c %s` for 16 bits, and `%I %D %U %X`
for 32. It is slow: in the game, redraw a number only when it changes.
Shadows and outlines exist in the bitmap modes.

With `PRINT_USE_FRAME=TRUE`, a frame keeps the text inside a window:

```c
Print_DrawBox(4, 10, 24, 11);
Print_SetFrame(5, 11, 22, 9);   // X, Y, width, height
Print_DrawText(g_Story);
Print_DisableFrame();
```

Positions become relative to the frame, lines break at its right border, and
what does not fit below is not drawn. `Print_ClearFrame()` clears only the window.
With `PRINT_USE_DRAW_STYLE=TRUE`, `Print_SetDrawStyle()` selects simple, double,
dashed or plain lines and boxes. The font must have these characters, as
`font_mgl_sample6.h` and `font_mgl_sample8.h` do. Example: `s_text`.
These options change the engine: see [engine options](build-system.md#engine-options).

The fonts are in `engine/content/font/`. A font and your tiles share the 256
patterns, so choose the first pattern of the font accordingly.

## V9990

`v9990` drives the Graphics 9000 card: its tile modes P1 and P2, bitmap modes,
scrolling, sprites, palette and commands. See `s_v9990`.
