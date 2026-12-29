// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄▄                ▄▄      
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ▀█▄  ▄▀██ ▄█▄█ ██▀▄ ██  ▄███
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▄▄█▀ ▀▄██ ██ █ ██▀  ▀█▄ ▀█▄▄
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘                 ▀▀
//  Real-time clock module sample
//─────────────────────────────────────────────────────────────────────────────

//=============================================================================
// INCLUDES
//=============================================================================
#include "msxgl.h"

//=============================================================================
// DEFINES
//=============================================================================

// Font info
struct FontData
{
	const u8* data;
	const c8* name;
};

// Screen mode infp
struct ModeData
{
	const c8* name;
	u8        mode;
};

// Pages
enum PAGE
{
	PAGE_TEXT = 0,	// Sample text
	PAGE_FONT,		// All the characters of the font
	PAGE_FRAME,		// Boxes and text frame
	PAGE_MAX,
};

//=============================================================================
// READ-ONLY DATA
//=============================================================================

// Fonts data
#include "font/font_mgl_std0.h"
#include "font/font_mgl_std1.h"
#include "font/font_mgl_std2.h"
#include "font/font_mgl_std3.h"
#include "font/font_mgl_mini2.h"
#include "font/font_mgl_sample6.h"
#include "font/font_tsm9900.h"
#include "font/font_notjam_clean8.h"
#include "font/font_notjam_crooked8.h"
#include "font/font_notjam_manuscript8.h"
#include "font/font_notjam_oldpeculiar8.h"
#include "font/font_notjam_prophet8.h"

// Font list
const struct FontData g_Fonts[] = 
{
	{ NULL,					"Main-ROM system font" },
	{ g_Font_MGL_Std0,		"MGL Standard 0" },
	{ g_Font_MGL_Std1,		"MGL Standard 1" },
	{ g_Font_MGL_Std2,		"MGL Standard 2" },
	{ g_Font_MGL_Std3,		"MGL Standard 3" },
	{ g_Font_MGL_Mini2,		"MGL Mini 2" },
	{ g_Font_MGL_Sample6,	"MGL Sample 6px" },
	{ g_Font_TMS9900,		"TMS 9900" },
	{ g_Font_NotJam_Clean8,			"NotJam Clean" },
	{ g_Font_NotJam_Crooked8,		"NotJam Crooked" },
	{ g_Font_NotJam_Manuscript8,	"NotJam Manuscript" },
	{ g_Font_NotJam_OldPeculiar8,	"NotJam Old Peculiar" },
	{ g_Font_NotJam_Prophet8,		"NotJam Prophet" },
};

// Modes data
const struct ModeData g_Modes[] =
{
	{ "Text1 (SC0 W40)", VDP_MODE_TEXT1		},
	{ "Graph1 (SC1)",    VDP_MODE_GRAPHIC1	},
	{ "Graph2 (SC2)",    VDP_MODE_GRAPHIC2	},
#if (MSX_VERSION >= MSX_2)
	{ "Text2 (SC0 W80)", VDP_MODE_TEXT2		},
	{ "Graph3 (SC4)",    VDP_MODE_GRAPHIC3	},
#endif
};

// Sample text
const c8* g_SampleText =
	"(x+7)*42=(10h>>x)^2-3\n\n"
	"\"Nous sommes au 21e siecle ; toute la Gaule est occupee par les PC, Mac, Xbox, Switch et autres Playstation..."
	"Toute ? Non ! Car une association de fanatiques resiste encore et toujours a l'envahisseur, "
	"en proposant un site qui fleure bon les annees 80, "
	"entierement consacre au culte d'un standard fabuleux : le MSX !\"\n"
	"Bienvenue au MSX Village, le site des irreductibles Gaulois du MSX !";

// Animation characters
const u8 g_ChrAnim[] = { '|', '\\', '-', '/' };

//=============================================================================
// MEMORY DATA
//=============================================================================

u8 g_CurrentFont = 1;
u8 g_CurrentMode = 0;
u8 g_Page = PAGE_TEXT;

//=============================================================================
// HELPER FUNCTIONS
//=============================================================================

//-----------------------------------------------------------------------------
// Draw a box of each style, and a text kept in a window
void DrawFrame()
{
	for (u8 i = 0; i < PRINT_DRAW_STYLE_MAX; ++i)
	{
		Print_SetDrawStyle(i);
		Print_DrawBox(i * 8, 6, 7, 3);
	}
	Print_SetDrawStyle(PRINT_DRAW_STYLE_DOUBLE);
	Print_DrawBox(4, 10, 24, 11);
	Print_SetFrame(5, 11, 22, 9); // Inside the box
	Print_DrawText(g_SampleText); // The end does not fit: it is not drawn
	Print_DisableFrame();
}

//-----------------------------------------------------------------------------
// Draw page
void DrawPage()
{
	VDP_SetMode(g_Modes[g_CurrentMode].mode);
	VDP_SetColor(0xF0);
	VDP_FillVRAM_16K(0, 0x0000, 0x4000); // Clear VRAM
	
	if (g_Page == PAGE_FRAME)
		Print_SetTextFont(g_Font_MGL_Sample6, 1); // It has the characters of the boxes
	else
		Print_SetTextFont(g_Fonts[g_CurrentFont].data, 1);
	Print_SetColor(0xF, 0x0);

	Print_SetPosition(0, 0);
	Print_DrawText("MSXgl - TEXT MODE SAMPLE");
	Print_SetPosition(0, 1);
	Print_DrawCharX('-', g_PrintData.ScreenWidth);

	Print_DrawText("\n\nMode: ");
	Print_DrawText(g_Modes[g_CurrentMode].name);

	Print_DrawText("\nFont: ");
	Print_DrawText((g_Page == PAGE_FRAME) ? "MGL Sample 6px" : g_Fonts[g_CurrentFont].name);

#if (MSX_VERSION >= MSX_2)
	if (g_Modes[g_CurrentMode].mode == VDP_MODE_TEXT2)
	{
		VDP_SetBlinkColor(0xB0);
		VDP_SetInfiniteBlink();
		VDP_CleanBlinkScreen();
		VDP_SetBlinkLine(0);
		VDP_SetBlinkChunkMask(0, 3, 0b11111000);
		VDP_SetBlinkChunkMask(0, 4, 0b11111000);
		VDP_SetBlinkChunk(0, 6);
		VDP_SetBlinkTile(0, 8);
		VDP_SetBlinkTile(76, 11);
		VDP_SetBlinkLine(23);
	}
#endif // (MSX_VERSION >= MSX_2)

	if (g_Page == PAGE_FRAME)
		DrawFrame();
	else if (g_Page == PAGE_FONT)
	{
		Print_DrawText("\n\n");
		const struct Print_Data* data = Print_GetFontInfo();
		for (u8 j = 0; j < 16; ++j)
		{
			Print_DrawHex8(j * 16);
			Print_DrawText("  ");
			for (u8 i = 0; i < 16; ++i)
			{
				u8 chr = j * 16 + i;
				if ((chr >= data->CharFirst) && (chr <= data->CharLast))
					Print_DrawChar(chr);
				else
					Print_Space();
			}
			Print_Return();
		}
	}
	else
	{
		Print_DrawText("\n\nSample: ");
		Print_DrawText(g_SampleText);
	}
	
	Print_SetPosition(0, 23);
	Print_DrawText("<> Scr Mode  ^v Font  F1 Page");
}

//=============================================================================
// MAIN LOOP
//=============================================================================

//-----------------------------------------------------------------------------
// Program entry point
void main()
{
	DrawPage();

	u8 count = 0;
	while (!Keyboard_IsKeyPressed(KEY_ESC))
	{
		// Change screen mode
		if (Keyboard_IsKeyPressed(KEY_RIGHT))
		{
			g_CurrentMode++;
			g_CurrentMode %= numberof(g_Modes);
			DrawPage();
		}
		else if (Keyboard_IsKeyPressed(KEY_LEFT))
		{
			g_CurrentMode += numberof(g_Modes) - 1;
			g_CurrentMode %= numberof(g_Modes);
			DrawPage();
		}

		// Change font
		if (Keyboard_IsKeyPressed(KEY_UP))
		{
			g_CurrentFont += numberof(g_Fonts) - 1;
			g_CurrentFont %= numberof(g_Fonts);
			DrawPage();
		}
		else if (Keyboard_IsKeyPressed(KEY_DOWN))
		{
			g_CurrentFont++;
			g_CurrentFont %= numberof(g_Fonts);
			DrawPage();
		}
		if (Keyboard_IsKeyPressed(KEY_F1))
		{
			g_Page++;
			g_Page %= PAGE_MAX;
			DrawPage();
		}
		
		// Update character animation
		Print_SetPosition(g_PrintData.ScreenWidth-1, 0);
		Print_DrawChar(g_ChrAnim[count++ & 0x03]);
	}

	BIOS_Exit(0);
}