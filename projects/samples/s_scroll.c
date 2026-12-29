// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄▄                ▄▄      
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ▀█▄  ▄▀██ ▄█▄█ ██▀▄ ██  ▄███
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▄▄█▀ ▀▄██ ██ █ ██▀  ▀█▄ ▀█▄▄
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘                 ▀▀
//  Multi-directionnal scrolling sample
//
// Scrolling parameters (source data format, output window and used fetaures) 
// are defined in  msxgl_config.h for optimization purpose (the 'scroll' module 
// is optimized at compile time to useonly necessary features).
//─────────────────────────────────────────────────────────────────────────────
#include "msxgl.h"
#include "scroll.h"
#include "asm.h"
#include "sprite_fx.h"

//=============================================================================
// DEFINES
//=============================================================================

// Library's logo
#define MSX_GL "\x02\x03\x04\x05"

#if (MSX_VERSION & MSX_1)
	#define SET_SPRITE		VDP_SetSpriteSM1
#else
	#define SET_SPRITE		VDP_SetSpriteExUniColor
#endif

// Character position. The map shows the street at the bottom of the window:
// the character walks on it, its feet between the top of the sidewalk and the
// end of the street.
#define PLAYER_X			70
#define PLAYER_STREET_TOP	((SCROLL_DST_Y + SCROLL_DST_H - 2) * 8)	// First line of the sidewalk
#define PLAYER_STREET_END	((SCROLL_DST_Y + SCROLL_DST_H) * 8)		// Line after the street
#define PLAYER_MIN_Y		(PLAYER_STREET_TOP + 3 - 33)
#define PLAYER_MAX_Y		(PLAYER_STREET_END - 33)

// Character patterns: the shapes used by the sample, then their mirrored copy
#define PLAYER_SHAPE_NUM	7
#define PLAYER_PATTERN_RIGHT	32
#define PLAYER_PATTERN_LEFT		(PLAYER_PATTERN_RIGHT + PLAYER_SHAPE_NUM * 16)

//=============================================================================
// READ-ONLY DATA
//=============================================================================

// Fonts
#include "font/font_mgl_sample8.h"
// Tiles
#include "content/tile/data_tile_gm2.h"
#include "content/tile/data_map_gm2.h"
// Sprites by GrafxKid (https://opengameart.org/content/super-random-sprites)
#include "content/data_sprt_layer.h"

//=============================================================================
// MEMORY DATA
//=============================================================================

// Scrolling speed
i8 g_ScrollSpeed = 1;

// V-blank counter, modified asynchronously by H_TIMI.
volatile u8 g_VBlankCounter = 0;

// H-blank phase
u8 g_HBlank = 0;

// Complete next-frame SAT: mask sprites, composed character and terminator.
VDP_Sprite g_ShadowSAT[32];

// Side the character looks at
bool g_bFaceLeft = FALSE;

// Vertical position of the character
u8 g_PlayerY = PLAYER_MAX_Y - 4;

// One mirrored 16x16 shape
u8 g_FlipBuffer[32];

//=============================================================================
// HELPER FUNCTIONS
//=============================================================================

#if ((SCROLL_ADJUST) && (SCROLL_ADJUST_SPLIT))
//-----------------------------------------------------------------------------
// H-Blank interrupt hook
void HBlankHook()
{
	if (g_HBlank == 0)
	{
		Scroll_HBlankAdjust(1);
		g_HBlank++;
	}
	else
	{
		Scroll_HBlankAdjust(2);
	}
}

//-----------------------------------------------------------------------------
// H_KEYI interrupt hook
__NAKED void InterruptHook()
{
	__asm
		// Preserve the context of code interrupted at an arbitrary instruction.
		push af
		push bc
		push de
		push hl
		push ix
		push iy
		// Get S#1
		ld a,1
		out (P_VDP_ADDR),a
		ld a,+(0x80 + 15)
		out (P_VDP_ADDR),a
		in a,(P_VDP_STAT)
		// Call H-Blank if bit #0 of S#1 is set
		rrca
		jp nc,no_hblank
		call HBlankHook	// call to C function HBlankHook()
		di	// VDP_SetAdjustOffset may have re-enabled interruptions
	no_hblank:
		// Reset R#15 to S#0
		xor a
		out (P_VDP_ADDR),a
		ld a,+(0x80 + 15)
		out (P_VDP_ADDR),a
		pop iy
		pop ix
		pop hl
		pop de
		pop bc
		pop af
		ret
	__endasm;
}
#endif // ((SCROLL_ADJUST) && (SCROLL_ADJUST_SPLIT))

//-----------------------------------------------------------------------------
// H_TIMI interrupt hook
void VBlankHook()
{
	g_VBlankCounter++;
}

//-----------------------------------------------------------------------------
// Wait for V-Blank period
void WaitVBlank()
{
	// Always wait for a new V-blank: an iteration that took more than a frame
	// must not commit its transfers in the middle of the displayed picture.
	u8 count = g_VBlankCounter;
	while (g_VBlankCounter == count) {}
	#if ((SCROLL_ADJUST) && (SCROLL_ADJUST_SPLIT))
	g_HBlank = 0;
	Scroll_HBlankAdjust(0);
	#endif
}

//=============================================================================
// MAIN LOOP
//=============================================================================

//-----------------------------------------------------------------------------
// Program entry point
void main()
{
	// Initialize video
	#if !(MSX_VERSION & MSX_1)
	VDP_SetMode(VDP_MODE_GRAPHIC3); // Screen mode 4 (G3)
	#else
	VDP_SetMode(VDP_MODE_GRAPHIC2); // Screen mode 2 (G2)
	#endif
	// VRAM Tables Address
	VDP_SetLayoutTable(0x3800);
	VDP_SetColorTable(0x2000);
	VDP_SetPatternTable(0x0000);
	VDP_SetSpritePatternTable(0x1800);
	VDP_SetSpriteAttributeTable(0x3E00);
	// Setup video
	VDP_SetColor(0xF0);
	VDP_ClearVRAM();
	#if ((SCROLL_ADJUST) && (SCROLL_ADJUST_SPLIT))
	BIOS_SetHookCallback(H_KEYI, InterruptHook);
	VDP_EnableHBlank(TRUE);
	#endif
	BIOS_SetHookCallback(H_TIMI, VBlankHook);
	VDP_EnableVBlank(TRUE);

	// Initialize text
	Print_SetTextFont(g_Font_MGL_Sample8, 96);
	VDP_FillLayout_GM2(96, 0, 0, 32, 24);
	// Header
	Print_DrawText(MSX_GL " SCROLL SAMPLE");
	Print_DrawLineH(0, 1, 32);
	// Footer
	Print_DrawLineH(0, 22, 32);
	Print_SetPosition(0, 23);
	Print_DrawFormat("\x81\x82\x80:Scroll \x83:Speed(%i)", g_ScrollSpeed);

	// Load tiles pattern
	VDP_LoadPattern_GM2(g_DataMapGM2_Patterns, 94, 0);
	VDP_LoadColor_GM2(g_DataMapGM2_Colors, 94, 0);
	
	// Initialize scroll module
	u8 sprt = Scroll_Initialize((u16)g_DataMapGM2_Names);
	Scroll_SetOffsetV(16);

	// Initialize sprite
	// VDP_EnableSprite(TRUE);
	VDP_SetSpriteFlag(VDP_SPRITE_SIZE_16 | VDP_SPRITE_SCALE_2);
	VDP_LoadSpritePattern(g_DataSprtLayer, PLAYER_PATTERN_RIGHT, PLAYER_SHAPE_NUM * 16);
	for (u8 i = 0; i < PLAYER_SHAPE_NUM * 4; ++i)
	{
		SpriteFX_FlipHorizontal16(g_DataSprtLayer + i * 32, g_FlipBuffer);
		VDP_LoadSpritePattern(g_FlipBuffer, PLAYER_PATTERN_LEFT + i * 4, 4);
	}
	SET_SPRITE(sprt+0, PLAYER_X, PLAYER_MAX_Y - 4, PLAYER_PATTERN_RIGHT + 0, COLOR_BLACK);
	SET_SPRITE(sprt+1, PLAYER_X, PLAYER_MAX_Y - 4, PLAYER_PATTERN_RIGHT + 4, COLOR_WHITE);
	SET_SPRITE(sprt+2, PLAYER_X, PLAYER_MAX_Y - 4, PLAYER_PATTERN_RIGHT + 8, COLOR_LIGHT_RED);
	VDP_DisableSpritesFrom(sprt+3);
	VDP_ReadVRAM(g_SpriteAttributeLow, g_SpriteAttributeHigh,
		(u8*)g_ShadowSAT, (u16)(sprt + 4) * sizeof(VDP_Sprite));

	u8 frame = 0;
	u8 prevRow8 = 0xFF;
	while (1)
	{
		// Prepare the complete logical state of the next frame in RAM.
		u8 shape = 6;

		u8 row8 = Keyboard_Read(8);
		// Update scrolling speed
		if (IS_KEY_PRESSED(row8, KEY_SPACE) && !IS_KEY_PRESSED(prevRow8, KEY_SPACE))
		{
			if (g_ScrollSpeed < 8)
				g_ScrollSpeed++;
			else
				g_ScrollSpeed = 1;
			Print_SetPosition(19, 23);
			Print_DrawInt(g_ScrollSpeed);
		}
		else if (IS_KEY_PRESSED(row8, KEY_HOME) && !IS_KEY_PRESSED(prevRow8, KEY_HOME))
		{
			if (g_ScrollSpeed > 1)
				g_ScrollSpeed--;				
			else
				g_ScrollSpeed = 7;
			Print_SetPosition(19, 23);
			Print_DrawInt(g_ScrollSpeed);
		}
		// Update horizontal scrolling offset
		if (IS_KEY_PRESSED(row8, KEY_RIGHT))
		{
			Scroll_SetOffsetH(g_ScrollSpeed);
			g_bFaceLeft = FALSE;
			shape = (frame >> 2) % 6;
		}
		else if (IS_KEY_PRESSED(row8, KEY_LEFT))
		{
			Scroll_SetOffsetH(-g_ScrollSpeed);
			g_bFaceLeft = TRUE;
			shape = (frame >> 2) % 6;
		}
		// Update vertical position: from the sidewalk to the end of the street
		if (IS_KEY_PRESSED(row8, KEY_DOWN))
		{
			if (g_PlayerY < PLAYER_MAX_Y)
				g_PlayerY++;
			shape = (frame >> 2) % 6;
		}
		else if (IS_KEY_PRESSED(row8, KEY_UP))
		{
			if (g_PlayerY > PLAYER_MIN_Y)
				g_PlayerY--;
			shape = (frame >> 2) % 6;
		}
		prevRow8 = row8;

		u8 sprtOffsetX = g_Scroll_OffsetX & 0x7;
		g_ShadowSAT[sprt+0].X = PLAYER_X + sprtOffsetX;
		g_ShadowSAT[sprt+1].X = PLAYER_X + sprtOffsetX;
		g_ShadowSAT[sprt+2].X = PLAYER_X + sprtOffsetX;
		g_ShadowSAT[sprt+0].Y = g_PlayerY;
		g_ShadowSAT[sprt+1].Y = g_PlayerY;
		g_ShadowSAT[sprt+2].Y = g_PlayerY;
		u8 pattern = (g_bFaceLeft ? PLAYER_PATTERN_LEFT : PLAYER_PATTERN_RIGHT) + shape * 16;
		g_ShadowSAT[sprt+0].Pattern = pattern;
		g_ShadowSAT[sprt+1].Pattern = pattern + 4;
		g_ShadowSAT[sprt+2].Pattern = pattern + 8;
		Scroll_PrepareSAT(g_ShadowSAT);

		// Reserve the beginning of VBlank for one coherent SAT commit. The
		// name table has already been assembled in RAM before this point.
		WaitVBlank();
		Scroll_UpdateWithSAT(g_ShadowSAT, sprt + 4);

		frame++;
	}
}
