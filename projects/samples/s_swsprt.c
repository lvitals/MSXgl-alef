// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄▄                ▄▄      
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ▀█▄  ▄▀██ ▄█▄█ ██▀▄ ██  ▄███
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▄▄█▀ ▀▄██ ██ █ ██▀  ▀█▄ ▀█▄▄
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘                 ▀▀
//  VDP command sample
//─────────────────────────────────────────────────────────────────────────────

//=============================================================================
// INCLUDES
//=============================================================================
#include "msxgl.h"

//=============================================================================
// DEFINES
//=============================================================================

// Library's logo
#define MSX_GL6		"\x01\x02\x03\x04\x05\x06"
#define MSX_GL8		"\x02\x03\x04\x05"
// #define GET_OP(a)	(g_Operator == 0xFF) ? a : g_Operator
#define HEIGHT		212

// Vertical range of the sprite, between the header and the footer
#define SPRITE_MIN_Y	14
#define SPRITE_MAX_Y	(204 - 16 - 1)

// First line of a page in the VDP command coordinates
#define PAGE_Y(p)		((u16)(p) * 256)

// Number of sprite frames; the mirrored copies follow them in VRAM
#define FRAME_NUM		6

// Screen setting
struct ScreenSetting
{
	// Setup
	const c8*  Name;
	u8         Mode;
	u16        Width;
	u8         BPC;
	// Colors
	u8         Text;
	u8         Background;
	u8         Red;
	u8         White;
	u8         Gray;
	u8         Black;
	// Data
	const u8*  Font;
	const u8*  Data;
	const u8*  DataLMMC;
	const u16* Palette;
};

//=============================================================================
// MEMORY DATA
//=============================================================================

// Screen mode setting index
u8   g_SrcModeIndex;
u8   g_VBlank = 0;
u8   g_Frame = 0;
u8   g_DrawPage;              // Page being drawn; the other one is displayed
u16  g_BackX[2], g_BackY[2];  // Place of the background saved for each page
u16  SX, SY;
u8   g_Operator = 0xFF; // default
bool g_bMoving;
bool g_bFaceLeft = FALSE; // Side the sprite looks at

// Memory buffer to unpack compressed data
u8 g_LMMC2b_2[32*16*6];
u8 g_LMMC4b[16*16*6];
u8 g_LMMC4b_2[32*16*6];

// One mirrored frame, to be sent to the VRAM
u8 g_Mirror[32*16];

//=============================================================================
// READ-ONLY DATA
//=============================================================================

// Fonts
extern const u8 g_Font_MGL_Sample6[];
extern const u8 g_Font_MGL_Sample8[];

// Bitmaps by GrafxKid (https://opengameart.org/content/super-random-sprites)
extern const u8 g_DataBmp2b[];
extern const u8 g_DataBmp4b[];
extern const u8 g_DataBmp8b[];

// Screen mode settings
const struct ScreenSetting g_Settings[] =
{ //  Name                                       Mode             Width BPC Txt   BG    Red   White Gray  Black Font                Data         DataLMMC     Palette 
	{ MSX_GL6 " SOFTWARE SPRITE SAMPLE (S5/G4)", VDP_MODE_SCREEN5, 256,	4,	0xFF, 0xCC, 0x22, 0x33, 0x11, 0x11, g_Font_MGL_Sample6, g_DataBmp4b, g_LMMC4b,    NULL }, // 0
	{ MSX_GL8 " SOFTWARE SPRITE SAMPLE (S6/G5)", VDP_MODE_SCREEN6, 512,	2,	0xFF, 0x00, 0xFF, 0xAA, 0xAA, 0x55, g_Font_MGL_Sample8, g_DataBmp2b, g_LMMC2b_2,  NULL }, // 1
	{ MSX_GL8 " SOFTWARE SPRITE SAMPLE (S7/G6)", VDP_MODE_SCREEN7, 512,	4,	0xFF, 0xCC, 0x22, 0x33, 0x11, 0x11, g_Font_MGL_Sample8, g_DataBmp4b, g_LMMC4b_2,  NULL }, // 2
	{ MSX_GL6 " SOFTWARE SPRITE SAMPLE (S8/G7)", VDP_MODE_SCREEN8, 256,	8,	0xFF, COLOR8_DARKGREEN, COLOR8_GREEN, COLOR8_LIGHTGREEN, 0x6D, 0x00, g_Font_MGL_Sample6, g_DataBmp8b, g_DataBmp8b, NULL }, // 3
};

// Sign-of-life animation
const u8 chrAnim[] = { '|', '\\', '-', '/' };

//=============================================================================
// HELPER FUNCTIONS
//=============================================================================

void DisplaySprite(u8 page);

//-----------------------------------------------------------------------------
// Save the background of a page at the place of the sprite
void BackupBackground(u8 page)
{
	const struct ScreenSetting* src = &g_Settings[g_SrcModeIndex];
	u8 pixelWidth = src->Width / 256;
	u8 sprtWidth = pixelWidth * 16;
	u16 top = PAGE_Y(page);

	VDP_CommandHMMM(SX * pixelWidth - 2, top + SY, 0, top + HEIGHT + 16, sprtWidth + 4, 16);

	g_BackX[page] = SX;
	g_BackY[page] = SY;
}

//-----------------------------------------------------------------------------
//
void InitScreen()
{
	const struct ScreenSetting* src = &g_Settings[g_SrcModeIndex];

	//-------------------------------------------------------------------------
	// Setup variables
	u16 blockWidth = src->Width / 16;
	u16 blockBytes = 16 / 8 * src->BPC;
	u16 lineBytes = src->Width / 8 * src->BPC;
	u8 scale = 8 / src->BPC;
	u8 pixelWidth = src->Width / 256;
	u8 sprtWidth = pixelWidth * 16;

	// Initialize VDP, the display off until the screen is drawn: the previous
	// picture would be shown in the new mode and colors
	VDP_SetModeHidden(src->Mode);
	VDP_SetColor(src->Background);
	VDP_EnableSprite(FALSE);

	//-------------------------------------------------------------------------
	// Initialize background
	if (src->BPC == 2)
	{
		VDP_SetPaletteEntry(0, RGB16(1, 3, 1));
		VDP_SetPaletteEntry(1, RGB16(7, 3, 3)); // Beak and feet
		VDP_SetPaletteEntry(2, RGB16(0, 0, 0));
		VDP_SetPaletteEntry(3, RGB16(7, 7, 7));
	}
	else if (src->BPC == 4)
	{
		VDP_SetPaletteEntry(0, COLOR16_DEFAULT_0);
		VDP_SetPaletteEntry(1, COLOR16_DEFAULT_1);
		VDP_SetPaletteEntry(2, COLOR16_DEFAULT_2);
		VDP_SetPaletteEntry(3, COLOR16_DEFAULT_3);
		VDP_SetPaletteEntry(5, RGB16(4, 4, 4));
	}
	VDP_CommandHMMV(0, 0, src->Width, HEIGHT, src->Background);
	for (u8 i = 0; i < 255; ++i)
	{
		u16 x = Math_GetRandom16() % src->Width;
		u16 y = Math_GetRandom16() % (HEIGHT - 24) + 16;
		VDP_CommandLMMV(x, y, pixelWidth, 1, src->Red, VDP_OP_IMP);
		x = Math_GetRandom16() % src->Width;
		y = Math_GetRandom16() % (HEIGHT - 24) + 16;
		VDP_CommandLMMV(x, y, pixelWidth, 1, src->White, VDP_OP_IMP);
	}

	// Initialize sprite
	VDP_CommandHMMV(0, HEIGHT, sprtWidth * FRAME_NUM * 2, 16, 0);
	for (u8 i = 0; i < FRAME_NUM; ++i)
	{
		const u8* data = src->DataLMMC + i * (16 * 16 * pixelWidth);
		VDP_CommandLMMC(data, i * sprtWidth, HEIGHT, sprtWidth, 16, VDP_OP_TIMP);

		// Mirrored copy, for the other direction
		u8* dst = g_Mirror;
		for (u8 y = 0; y < 16; ++y)
		{
			data += sprtWidth;
			const u8* end = data;
			for (u8 x = 0; x < sprtWidth; ++x)
				*dst++ = *--end;
		}
		VDP_CommandLMMC(g_Mirror, (i + FRAME_NUM) * sprtWidth, HEIGHT, sprtWidth, 16, VDP_OP_TIMP);
	}

	//-------------------------------------------------------------------------
	// Initialize font
	Print_SetBitmapFont(src->Font);
	Print_SetColor(src->Text, src->Background);

	// Display header
	Print_SetPosition(0, 2);
	Print_DrawText(src->Name);
	Draw_LineH(0, src->Width - 1, 12, src->Text, 0);

	// Display footer
	Print_SetPosition(0, 204);
	Print_DrawText("\x81\x82\x80:Move \x83:Change mode");

	// Sign-of-life characters, to be copied to the pages
	VDP_CommandHMMV(0, HEIGHT + 32, 4 * 8, 8, src->Background);
	for (u8 i = 0; i < 4; ++i)
	{
		Print_SetPosition(i * 8, HEIGHT + 32);
		Print_DrawChar(chrAnim[i]);
	}

	// Same screen in the second page, then the sprite in both
	VDP_CommandHMMM(0, 0, 0, PAGE_Y(1), src->Width, HEIGHT);
	BackupBackground(0);
	BackupBackground(1);
	DisplaySprite(0);
	DisplaySprite(1);
	VDP_CommandWait();
	VDP_SetPage(0);
	g_DrawPage = 1;
	VDP_EnableDisplay(TRUE);
}

//-----------------------------------------------------------------------------
// Draw the sprite and the sign-of-life character in a page. The page is the
// hidden one: restoring the background and drawing the sprite take a good
// part of a frame, and the lines displayed meanwhile would miss the sprite.
void DisplaySprite(u8 page)
{
	const struct ScreenSetting* src = &g_Settings[g_SrcModeIndex];
	u8 pixelWidth = src->Width / 256;
	u8 sprtWidth = pixelWidth * 16;
	u16 top = PAGE_Y(page);

	// Restore background at the previous place
	VDP_CommandHMMM(0, top + HEIGHT + 16, g_BackX[page] * pixelWidth - 2, top + g_BackY[page], sprtWidth + 4, 16);

	// Backup background at the new place
	BackupBackground(page);

	// Draw the sprite
	u8 frame = g_bMoving ? ((g_Frame / 4) % FRAME_NUM) : 4;
	if (g_bFaceLeft)
		frame += FRAME_NUM;
	VDP_CommandLMMM(sprtWidth * frame, HEIGHT, SX * pixelWidth, top + SY, sprtWidth, 16, VDP_OP_TIMP);

	// Sign-of-life character
	VDP_CommandHMMM((g_Frame & 0x03) * 8, HEIGHT + 32, src->Width - 8, top + 2, 8, 8);
}

//-----------------------------------------------------------------------------
// VBlank interrupt
void VDP_InterruptHandler()
{
	g_VBlank = 1;
}

//-----------------------------------------------------------------------------
// Wait for V-Blank period
void WaitVBlank()
{
	g_VBlank = 0; // A new V-blank: the page must not change in the middle of the picture
	while (g_VBlank == 0) {}
	g_VBlank = 0;
	g_Frame++;
}

//=============================================================================
// MAIN LOOP
//=============================================================================

//-----------------------------------------------------------------------------
// Program entry point
void main()
{
	// Precalc
	for (u16 i = 0; i < 16*16*6; ++i)
	{
		u8 c, b = g_DataBmp4b[i >> 1];
		if ((i & 0x1) == 0)
			c = b >> 4;
		else // if ((i & 0x1) == 1)
			c = b & 0x0F;
		if (c == 3)
			c = 13;
		g_LMMC4b[i] = c;
		g_LMMC4b_2[2*i+0] = c;
		g_LMMC4b_2[2*i+1] = c;

		// 4 colors: black, white (grays too) and one for the beak and the feet,
		// which the 2-bit data draws in white
		u8 c2 = 3;
		if (c == 0)
			c2 = 0;
		else if (c == 1)
			c2 = 2;
		else if ((c == 6) || (c == 9))
			c2 = 1;
		g_LMMC2b_2[2*i+0] = c2;
		g_LMMC2b_2[2*i+1] = c2;
	}

	// Init
	g_SrcModeIndex = 3;

	SX = 64;
	SY = 64;
	InitScreen();

	bool bContinue = TRUE;
	while (bContinue)
	{
		// Draw the hidden page, then show it at the next V-blank
		DisplaySprite(g_DrawPage);
		VDP_CommandWait();
		WaitVBlank();
		VDP_SetPage(g_DrawPage);
		g_DrawPage ^= 1;

		u8 row = Keyboard_Read(KEY_ROW(KEY_DOWN));
		if ((row & KEY_FLAG(KEY_SPACE)) == 0)
		{
			if (g_SrcModeIndex < numberof(g_Settings) - 1)
				g_SrcModeIndex++;
			else
				g_SrcModeIndex = 0;
			InitScreen();
		}
		g_bMoving = FALSE;
		if ((row & KEY_FLAG(KEY_LEFT)) == 0)
		{
			g_bFaceLeft = TRUE;
			if (SX > 2)
			{
				SX--;
				g_bMoving = TRUE;
			}
		}
		else if ((row & KEY_FLAG(KEY_RIGHT)) == 0)
		{
			g_bFaceLeft = FALSE;
			if (SX < 256-16-2)
			{
				SX++;
				g_bMoving = TRUE;
			}
		}
		if ((row & KEY_FLAG(KEY_UP)) == 0)
		{
			if (SY > SPRITE_MIN_Y)
			{
				SY--;
				g_bMoving = TRUE;
			}
		}
		else if ((row & KEY_FLAG(KEY_DOWN)) == 0)
		{
			if (SY < SPRITE_MAX_Y)
			{
				SY++;
				g_bMoving = TRUE;
			}
		}

		if (Keyboard_IsKeyPressed(KEY_ESC))
			bContinue = FALSE;
	}
}