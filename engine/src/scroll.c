// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄▄                ▄▄  ▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ▀█▄  ▄█▀▀ ██▄▀ ▄█▀▄ ██  ██
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▄▄█▀ ▀█▄▄ ██   ▀█▄▀ ▀█▄ ▀█▄
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘  
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
#include "scroll.h"
#include "color.h"
#include "system_port.h"

//=============================================================================
// DEFINES
//=============================================================================

//=============================================================================
// READ-ONLY DATA
//=============================================================================

//=============================================================================
// MEMORY DATA
//=============================================================================

// Address of the source map data
u16 g_Scroll_Map;

#if (SCROLL_HORIZONTAL)
// Horizontal offset (in pixel)
u16 g_Scroll_OffsetX;
// Horizontal offset (in tiles)
u8 g_Scroll_TileX;
#endif

#if (SCROLL_VERTICAL)
// Vertical offset (in pixel)
u16 g_Scroll_OffsetY;
// Vertical offset (in tiles)
u8 g_Scroll_TileY;
#endif

#if (SCROLL_ADJUST)
u8 g_Scroll_Adjust;
static u8 g_Scroll_NextAdjust;
#endif

// The next name table is assembled outside VBlank, then committed in VRAM.
static u8 g_Scroll_Layout[(SCROLL_DST_W) * (SCROLL_DST_H)];
static bool g_Scroll_LayoutDirty;
static bool g_Scroll_Prepared;
#if (SCROLL_HORIZONTAL)
static u8 g_Scroll_NextStepX;
#endif

#if (((SCROLL_DST_X) == 0) && ((SCROLL_DST_W) == (SCROLL_SCREEN_W)) && \
	((((SCROLL_DST_W) * (SCROLL_DST_H)) & 0x0F) == 0))
// Fast prepared-layout commit. OUTI takes 18 cycles while OTIR takes 23;
// unrolling 16 bytes keeps the 640-byte high-speed scroll inside VBlank.
static __NAKED void Scroll_WritePreparedLayout()
{
	__asm
		// Set the destination address while protecting the VDP control pair.
		ld hl,(g_ScreenLayoutLow)
		ld de,+((SCROLL_DST_Y) * (SCROLL_SCREEN_W))
		add hl,de
		di
		// The name table is in the first 16 KB; reset the V9938/V9958 R#14
		// bank as VDP_WriteVRAM() would do for a 17-bit configuration.
		xor a
		out (P_VDP_ADDR),a
		ld a,+(0x80 + 14)
		out (P_VDP_ADDR),a
		ld a,l
		out (P_VDP_ADDR),a
		ld a,h
		and a,0x3F
		or a,+F_VDP_WRIT
		out (P_VDP_ADDR),a
		ei

		ld hl,g_Scroll_Layout
		ld c,+P_VDP_DATA
		ld de,+(((SCROLL_DST_W) * (SCROLL_DST_H)) / 16)
	fast_layout_loop:
		.rept 16
		outi
		.endr
		dec de
		ld a,d
		or e
		jp nz,fast_layout_loop
		ret
	__endasm;
}
#endif

// Source of the next name table and how each of its rows is cut by the wrap
// of the map: `head` bytes up to the right edge, then `tail` bytes from the
// start of the same row.
static const u8* g_Scroll_CopySrc;
static u8 g_Scroll_CopyHead;
static u8 g_Scroll_CopyTail;

// Assemble the next name table in RAM. A whole viewport changes when the
// scroll crosses a tile, at up to one crossing per frame: the rows are copied
// here without a call per row so that the frame is ready before its VBlank.
static __NAKED void Scroll_CopyLayout()
{
	__asm
		ld hl,(g_Scroll_CopySrc)
		ld de,g_Scroll_Layout
		ld a,+(SCROLL_DST_H)
	scroll_copy_row:
		push af
		push hl
		ld a,(g_Scroll_CopyHead)
		ld c,a
		ld b,0
		ldir
		ld a,(g_Scroll_CopyTail)
		or a
		jp z,scroll_copy_next
		ld bc,+(0x10000 - (SCROLL_SRC_W))
		add hl,bc
		ld c,a
		ld b,0
		ldir
	scroll_copy_next:
		pop hl
		ld bc,+(SCROLL_SRC_W)
		add hl,bc
		pop af
		dec a
		jp nz,scroll_copy_row
		ret
	__endasm;
}

//=============================================================================
// FUNCTIONS
//=============================================================================

//-----------------------------------------------------------------------------
// Initialize scrolling module
u8 Scroll_Initialize(u16 map)
{	
	g_Scroll_Map = map;

	#if (SCROLL_HORIZONTAL)
	g_Scroll_OffsetX = 0;
	g_Scroll_TileX = 0xFF;
	#endif

	#if (SCROLL_VERTICAL)
	g_Scroll_OffsetY = 0;
	g_Scroll_TileY = 0xFF;
	#endif

	#if (SCROLL_ADJUST)
	g_Scroll_Adjust = 0;
	g_Scroll_NextAdjust = 0;
	#endif
	g_Scroll_LayoutDirty = FALSE;
	g_Scroll_Prepared = FALSE;

	u8 sprtId = 0;
	
	#if ((SCROLL_HORIZONTAL) && (SCROLL_MASK))
	// Initialize mask sprites
	VDP_EnableSprite(TRUE);
	VDP_SetSpriteFlag(VDP_SPRITE_SIZE_16 | VDP_SPRITE_SCALE_2);
	VDP_FillVRAM(0xFF, g_SpritePatternLow + (SCROLL_MASK_PATTERN * 8), g_SpritePatternHigh, 8 * 4);
	sprtId = SCROLL_MASK_ID;
	u8 y = (SCROLL_DST_Y) * 8 - 1;
	for (u8 i = 0; i < (SCROLL_DST_H + 3) / 4; ++i)
	{
		VDP_SetSpriteExUniColor(sprtId++, 0, y, SCROLL_MASK_PATTERN, (u8)(SCROLL_MASK_COLOR + VDP_SPRITE_EC));
		y += 32;
	}
	y = (SCROLL_DST_Y) * 8 - 1;
	for (u8 i = 0; i < (SCROLL_DST_H + 3) / 4; ++i)
	{
		VDP_SetSpriteExUniColor(sprtId++, 0, y, SCROLL_MASK_PATTERN, SCROLL_MASK_COLOR);
		y += 32;
	}
	VDP_DisableSpritesFrom(sprtId);
	#endif
	
	return sprtId;
}

#if (SCROLL_HORIZONTAL)
//-----------------------------------------------------------------------------
// Set scrolling horizontal offset
void Scroll_SetOffsetH(i8 offset)
{
	if (offset > 0)
	{
	#if (SCROLL_WRAP)
		g_Scroll_OffsetX += offset;
		if (g_Scroll_OffsetX >= ((SCROLL_SRC_W) * 8))
			g_Scroll_OffsetX -= ((SCROLL_SRC_W) * 8);
	#else
		if (g_Scroll_OffsetX + offset < ((SCROLL_SRC_W) - (SCROLL_DST_W)) * 8)
			g_Scroll_OffsetX += offset;
		else
			g_Scroll_OffsetX = ((SCROLL_SRC_W) - (SCROLL_DST_W)) * 8;
	#endif
	}
	else // if (offset <= 0)
	{
	#if (SCROLL_WRAP)
		if (g_Scroll_OffsetX >= -offset)
			g_Scroll_OffsetX += offset;
		else
			g_Scroll_OffsetX += offset + ((SCROLL_SRC_W) * 8);
	#else
		if (g_Scroll_OffsetX > -offset)
			g_Scroll_OffsetX += offset;
		else
			g_Scroll_OffsetX = 0;
	#endif
	}
}
#endif // (SCROLL_HORIZONTAL)

#if (SCROLL_VERTICAL)
//-----------------------------------------------------------------------------
// Set scrolling vertical offset
void Scroll_SetOffsetV(i8 offset)
{
	if (offset > 0)
	{
		if (g_Scroll_OffsetY + offset < ((SCROLL_SRC_H) - (SCROLL_DST_H)) * 8)
			g_Scroll_OffsetY += offset;
		else
			g_Scroll_OffsetY = ((SCROLL_SRC_H) - (SCROLL_DST_H)) * 8;
	}
	else // if (offset <= 0)
	{
		if (g_Scroll_OffsetY > -offset)
			g_Scroll_OffsetY += offset;
		else
			g_Scroll_OffsetY = 0;
	}
}
#endif // (SCROLL_VERTICAL)

//-----------------------------------------------------------------------------
#if ((SCROLL_ADJUST) && (SCROLL_ADJUST_SPLIT))
// The adjustment must reach R#18 in the few scanlines between the line
// interrupt and the first line of the window, so the registers are written
// here directly. Steps 1 and 2 run in the interrupt handler, interrupts
// disabled; step 0 comes from the main program and protects its pair.
__NAKED void Scroll_HBlankAdjust(u8 adjust)
{
	// adjust: (SP+2); only AF and HL are changed
	__asm
		ld hl,2
		add hl,sp
		ld a,(hl)
		or a
		jp z,scroll_hblank_start
		dec a
		jp z,scroll_hblank_adjust
		// No more adjust
		xor a
		out (P_VDP_ADDR),a
		ld a,+(0x80 + 18)
		out (P_VDP_ADDR),a
		ret
	scroll_hblank_adjust:
		// Scrolling adjust, then the line where it ends
		ld a,(g_Scroll_Adjust)
		out (P_VDP_ADDR),a
		ld a,+(0x80 + 18)
		out (P_VDP_ADDR),a
		ld a,+(((SCROLL_DST_Y) + (SCROLL_DST_H)) * 8 - 4)
		out (P_VDP_ADDR),a
		ld a,+(0x80 + 19)
		out (P_VDP_ADDR),a
		ret
	scroll_hblank_start:
		// Frame start
		ld a,+((SCROLL_DST_Y) * 8 - 7)
		di
		out (P_VDP_ADDR),a
		ld a,+(0x80 + 19)
		ei
		out (P_VDP_ADDR),a
		ret
	__endasm;
}
#endif

//-----------------------------------------------------------------------------
// Prepare the next scrolling state in RAM. This may be called during the
// visible frame; no VDP state used by the current frame is changed here.
void Scroll_Prepare()
{	
	// Compute horizontal scrolling step
	#if (SCROLL_HORIZONTAL)
	u8  offsetStepX = g_Scroll_OffsetX & 0x7;
	u16 offsetTileX = g_Scroll_OffsetX >> 3;
	#endif
	
	// Compute vertical scrolling step
	#if (SCROLL_VERTICAL)
	u8  offsetStepY = g_Scroll_OffsetY & 0x7;
	u16 offsetTileY = g_Scroll_OffsetY >> 3;
	#endif
	
	// Set screen adjustment register
	#if (SCROLL_ADJUST)
	u8 adjust = 0;
	#if (SCROLL_HORIZONTAL)
	adjust |= offsetStepX;
	#endif
	#if (SCROLL_VERTICAL)
	adjust |= offsetStepY << 4;
	#endif
	g_Scroll_NextAdjust = adjust;
	#endif
	#if (SCROLL_HORIZONTAL)
	g_Scroll_NextStepX = offsetStepX;
	#endif
	g_Scroll_Prepared = TRUE;
	g_Scroll_LayoutDirty = FALSE;

	// Prepare a tightly packed name table only when the coarse tile changes.
	#if ((SCROLL_HORIZONTAL) && (SCROLL_VERTICAL))
	if ((offsetTileX == g_Scroll_TileX) && (offsetTileY == g_Scroll_TileY))
		return;
	#elif (SCROLL_HORIZONTAL)
	if (offsetTileX == g_Scroll_TileX)
		return;
	#elif (SCROLL_VERTICAL)
	if (offsetTileY == g_Scroll_TileY)
		return;
	#endif

	#if (SCROLL_HORIZONTAL)
	g_Scroll_TileX = offsetTileX;
	#define TILE_X offsetTileX
	#else
	#define TILE_X 0
	#endif
	#if (SCROLL_VERTICAL)
	g_Scroll_TileY = offsetTileY;
	#define TILE_Y offsetTileY
	#else
	#define TILE_Y 0
	#endif

	g_Scroll_CopySrc = (const u8*)g_Scroll_Map + ((SCROLL_SRC_Y) * (SCROLL_SRC_W)) +
		(TILE_Y * (SCROLL_SRC_W)) + TILE_X;
	g_Scroll_CopyHead = (SCROLL_DST_W);
	g_Scroll_CopyTail = 0;
	#if (SCROLL_WRAP)
	if (TILE_X + (SCROLL_DST_W) > (SCROLL_SRC_W))
	{
		g_Scroll_CopyHead = (SCROLL_SRC_W) - TILE_X;
		g_Scroll_CopyTail = (SCROLL_DST_W) - g_Scroll_CopyHead;
	}
	#endif
	Scroll_CopyLayout();
	g_Scroll_LayoutDirty = TRUE;
}

// Prepare the next scrolling state and place the mask sprites in a shadow
// SAT. Like Scroll_Prepare(), this does not touch the VDP: the loop over the
// masks stays out of VBlank, which is left to the transfers alone.
void Scroll_PrepareSAT(VDP_Sprite* sat)
{
	Scroll_Prepare();

	#if ((SCROLL_HORIZONTAL) && (SCROLL_MASK))
	VDP_Sprite* mask = sat + SCROLL_MASK_ID;
	u8 offsetStepX = g_Scroll_NextStepX + ((SCROLL_DST_X) * 8);
	for (u8 i = 0; i < (SCROLL_DST_H + 3) / 4; ++i)
		(mask++)->X = offsetStepX;
	offsetStepX += (((SCROLL_DST_W) - 1) * 8);
	for (u8 i = 0; i < (SCROLL_DST_H + 3) / 4; ++i)
		(mask++)->X = offsetStepX;
	#endif
}

// Commit the prepared state during VBlank.
static void Scroll_UpdateInternal(VDP_Sprite* sat, u8 satCount)
{
	if (!g_Scroll_Prepared)
		Scroll_Prepare();

	#if (SCROLL_ADJUST)
	g_Scroll_Adjust = g_Scroll_NextAdjust;
	#if (!SCROLL_ADJUST_SPLIT)
	VDP_SetAdjustOffset(g_Scroll_Adjust);
	#endif
	#endif

	// Update sprite mask position. Only X follows the adjustment: with the
	// screen split R#18 is back to 0 before the next frame starts, so the
	// vertical nibble never moves the display and Y must stay as initialized.
	// With a shadow SAT the masks were already placed by Scroll_PrepareSAT().
	#if ((SCROLL_HORIZONTAL) && (SCROLL_MASK))
	if (!sat)
	{
		u8 sprtId = SCROLL_MASK_ID;
		u8 offsetStepX = g_Scroll_NextStepX + ((SCROLL_DST_X) * 8);
		for (u8 i = 0; i < (SCROLL_DST_H + 3) / 4; ++i)
			VDP_SetSpritePositionX(sprtId++, offsetStepX);
		offsetStepX += (((SCROLL_DST_W) - 1) * 8);
		for (u8 i = 0; i < (SCROLL_DST_H + 3) / 4; ++i)
			VDP_SetSpritePositionX(sprtId++, offsetStepX);
	}
	#endif

	// Commit masks, composed sprites and terminator in one contiguous transfer.
	// This is deliberately before the name table, whose update can be lengthy.
	if (sat && satCount)
		VDP_WriteVRAM((const u8*)sat, g_SpriteAttributeLow,
			g_SpriteAttributeHigh, (u16)satCount * sizeof(VDP_Sprite));

	if (!g_Scroll_LayoutDirty)
	{
		g_Scroll_Prepared = FALSE;
		return;
	}

	// The common full-width case is one contiguous transfer instead of one
	// setup per row. Other window shapes retain row-wise commits.
	u16 dst = g_ScreenLayoutLow + ((SCROLL_DST_Y) * SCROLL_SCREEN_W) + (SCROLL_DST_X);
	#if (((SCROLL_DST_X) == 0) && ((SCROLL_DST_W) == (SCROLL_SCREEN_W)))
		#if ((((SCROLL_DST_W) * (SCROLL_DST_H)) & 0x0F) == 0)
		Scroll_WritePreparedLayout();
		#else
		VDP_WriteVRAM_16K(g_Scroll_Layout, dst, (SCROLL_DST_W) * (SCROLL_DST_H));
		#endif
	#else
	const u8* src = g_Scroll_Layout;
	for (u8 y = 0; y < (SCROLL_DST_H); ++y)
	{
		VDP_WriteVRAM_16K(src, dst, (SCROLL_DST_W));
		src += (SCROLL_DST_W);
		dst += SCROLL_SCREEN_W;
	}
	#endif
	g_Scroll_LayoutDirty = FALSE;
	g_Scroll_Prepared = FALSE;
}

void Scroll_Update()
{
	Scroll_Prepare();
	Scroll_UpdateInternal(0, 0);
}

void Scroll_UpdateWithSAT(VDP_Sprite* sat, u8 count)
{
	Scroll_UpdateInternal(sat, count);
}
