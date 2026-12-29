// Tests of the features added after MSXgl 1.5.3. No hardware is needed besides an
// MSX2. Each test returns 0, or the number of its first check that failed.
#include "msxgl.h"
#include "psg.h"
#include "game/pawn.h"
#include "../test.h"
#include "font/font_mgl_sample8.h"

//=============================================================================
// PAWN
//=============================================================================

const Pawn_Sprite g_PawnLayers[] = { { 0, 0, 0, COLOR_WHITE, 0 } };
const Pawn_Frame g_PawnFrames[] = { { 0, 1, NULL }, { 4, 1, NULL } };
const Pawn_Action g_PawnActions[] =
{
	{ g_PawnFrames, 2, TRUE, TRUE },
	{ g_PawnFrames, 2, FALSE, TRUE },
	{ g_PawnFrames, 2, TRUE, TRUE },
};
Pawn g_Pawn1;
u8 g_ActionCalls;

u8 ChooseAction() { g_ActionCalls++; return 2; }

// Number of updates before the action changes (0: never)
u8 CountUpdates(u8 action)
{
	Pawn_SetAction(&g_Pawn1, action);
	for (u8 i = 1; i < 20; ++i)
	{
		Pawn_Update(&g_Pawn1);
		if (Pawn_GetAction(&g_Pawn1) != action)
			return i;
	}
	return 0;
}

u8 Test_PawnAction()
{
	VDP_SetMode(VDP_MODE_SCREEN5);
	Pawn_Initialize(&g_Pawn1, g_PawnLayers, 1, 0, g_PawnActions);
	CHECK(1, CountUpdates(1) == 3);
	CHECK(2, Pawn_GetAction(&g_Pawn1) == 0); // Without callback
	Pawn_SetDefaultAction(&g_Pawn1, ChooseAction);
	g_ActionCalls = 0;
	CHECK(3, CountUpdates(1) == 3);
	CHECK(4, Pawn_GetAction(&g_Pawn1) == 2);
	CHECK(5, g_ActionCalls == 1);
	CHECK(6, CountUpdates(2) == 0); // It loops
	CHECK(7, g_ActionCalls == 1);
	Pawn_SetDefaultAction(&g_Pawn1, NULL);
	CHECK(8, CountUpdates(1) == 3);
	CHECK(9, Pawn_GetAction(&g_Pawn1) == 0);
	return 0;
}

//=============================================================================
// VDP
//=============================================================================

u8 Test_GetSprite()
{
	static const u8 modes[] = { VDP_MODE_SCREEN1, VDP_MODE_SCREEN5, VDP_MODE_SCREEN8 };
	static const u8 index[] = { 0, 7, 31 };
	for (u8 m = 0; m < numberof(modes); ++m)
	{
		VDP_SetMode(modes[m]);
		if (modes[m] == VDP_MODE_SCREEN8)
			VDP_SetSpriteAttributeTable(0x1FA00); // Above the first 64 KB
		VDP_FillVRAM(0, g_SpriteAttributeLow, g_SpriteAttributeHigh, 128);
		for (u8 i = 0; i < numberof(index); ++i)
			VDP_SetSpriteSM1(index[i], 200 + i, 100 + i, 40 + i * 4, 0x80 + i);
		for (u8 i = 0; i < numberof(index); ++i)
		{
			u8 num = m * 40 + i * 10;
			CHECK(num + 1, VDP_GetSpritePositionX(index[i]) == 200 + i);
			CHECK(num + 2, VDP_GetSpritePositionY(index[i]) == 100 + i);
			CHECK(num + 3, VDP_GetSpritePattern(index[i]) == 40 + i * 4);
			CHECK(num + 4, VDP_GetSpriteColorSM1(index[i]) == 0x80 + i);
		}
	}
	return 0;
}

//=============================================================================
// PRINT
//=============================================================================

// Compare a line of the SCREEN 1 layout with a text; '.' is an empty tile
bool IsLine(u8 x, u8 y, const c8* str)
{
	for (; *str; ++x, ++str)
	{
		u8 tile = VDP_Peek(g_ScreenLayoutLow + y * 32 + x, g_ScreenLayoutHigh);
		if (tile != ((*str == '.') ? 0 : *str - PRINT_DATA.CharFirst + PRINT_DATA.PatternOffset))
			return FALSE;
	}
	return TRUE;
}

u8 Test_FrameText()
{
	VDP_SetMode(VDP_MODE_SCREEN1);
	VDP_ClearVRAM();
	Print_SetTextFont(PRINT_DEFAULT_FONT, 1);
	CHECK(1, !Print_IsFramed());

	Print_SetFrame(5, 3, 6, 3);
	CHECK(2, Print_IsFramed());
	Print_DrawText("ABCDEFGH\nIJ");
	CHECK(3, IsLine(4, 3, ".ABCDEF."));
	CHECK(4, IsLine(4, 4, ".GH....."));
	CHECK(5, IsLine(4, 5, ".IJ....."));

	// Relative position, right border, nothing below
	Print_DrawTextAt(4, 1, "KLMNOPQRSTUVWXYZ");
	CHECK(6, IsLine(4, 4, ".GH..KL."));
	CHECK(7, IsLine(4, 5, ".MNOPQR."));
	CHECK(8, IsLine(0, 6, "................................"));

	// A long text never comes back to the top
	for (u16 i = 0; i < 2000; ++i)
		Print_DrawChar('#');
	CHECK(9, IsLine(4, 2, "........"));
	CHECK(10, IsLine(4, 3, ".ABCDEF."));

	Print_ClearFrame(0);
	CHECK(11, IsVRAMFilled(g_ScreenLayoutLow, g_ScreenLayoutHigh, 768, 0));
	Print_DrawChar('Z');
	CHECK(12, IsLine(4, 3, ".Z......"));
	VDP_FillVRAM(1, g_ScreenLayoutLow, g_ScreenLayoutHigh, 768);
	Print_ClearFrame(0);
	CHECK(13, VDP_Peek(g_ScreenLayoutLow + 3 * 32 + 4, g_ScreenLayoutHigh) == 1);
	CHECK(14, IsLine(5, 3, "......") && IsLine(5, 5, "......"));
	CHECK(15, VDP_Peek(g_ScreenLayoutLow + 3 * 32 + 11, g_ScreenLayoutHigh) == 1);
	CHECK(16, VDP_Peek(g_ScreenLayoutLow + 6 * 32 + 5, g_ScreenLayoutHigh) == 1);

	// The tabulations start at the left border
	Print_SetTabSize(4);
	Print_DrawText("A\tB");
	CHECK(17, IsLine(5, 3, "A...B."));

	// Up to the right border of the screen
	Print_SetFrame(28, 10, 4, 2);
	Print_ClearFrame(0);
	Print_DrawText("ABCDE");
	CHECK(18, IsLine(28, 10, "ABCD") && IsLine(28, 11, "E..."));

	// Without frame
	Print_DisableFrame();
	CHECK(19, !Print_IsFramed());
	Print_ClearFrame(0);
	CHECK(20, IsVRAMFilled(g_ScreenLayoutLow, g_ScreenLayoutHigh, 768, 0));
	Print_DrawTextAt(30, 2, "ABC\nD");
	CHECK(21, IsLine(30, 2, "AB"));
	CHECK(22, IsLine(0, 3, "C.") && IsLine(0, 4, "D."));
	return 0;
}

// Tell if a rectangle of the SCREEN 5 has only one color (X and width even)
bool IsRect(u8 x, u8 y, u16 width, u8 height, u8 val)
{
	for (; height; --height, ++y)
		if (!IsVRAMFilled(y * 128 + x / 2, 0, width / 2, val))
			return FALSE;
	return TRUE;
}

u8 Test_FrameBitmap()
{
	VDP_SetMode(VDP_MODE_SCREEN5);
	VDP_CommandHMMV(0, 0, 256, 212, 0x11);
	VDP_CommandWait();
	Print_SetBitmapFont(g_Font_MGL_Sample8);
	Print_SetColor(15, 4);

	Print_SetFrame(40, 24, 32, 16);
	Print_ClearFrame(4);
	CHECK(1, IsRect(40, 24, 32, 16, 0x44));
	CHECK(2, IsRect(38, 24, 2, 16, 0x11) && IsRect(72, 24, 2, 16, 0x11));
	CHECK(3, IsRect(40, 23, 32, 1, 0x11) && IsRect(40, 40, 32, 1, 0x11));
	Print_DrawText("#########");
	VDP_CommandWait();
	CHECK(4, !IsRect(64, 24, 8, 8, 0x44) && !IsRect(64, 32, 8, 8, 0x44));
	CHECK(5, IsRect(72, 24, 8, 16, 0x11) && IsRect(40, 40, 32, 8, 0x11));

	// Up to the right and bottom borders of the screen
	Print_SetFrame(224, 196, 32, 16);
	Print_ClearFrame(4);
	CHECK(6, IsRect(224, 196, 32, 16, 0x44));
	for (u8 i = 0; i < 200; ++i)
		Print_DrawChar('#');
	VDP_CommandWait();
	CHECK(7, !IsRect(248, 196, 8, 8, 0x44) && !IsRect(224, 204, 8, 8, 0x44));
	CHECK(8, IsRect(0, 0, 256, 24, 0x11) && IsRect(0, 40, 256, 156, 0x11));
	CHECK(9, IsRect(0, 196, 224, 16, 0x11));
	Print_DisableFrame();
	return 0;
}

// Tell if the last drawing used these characters
bool IsDrawn(u8 num, const u8* chars)
{
	if (g_TextLen != num)
		return FALSE;
	for (u8 i = 0; i < num; ++i)
		if ((u8)g_Text[i] != chars[i])
			return FALSE;
	return TRUE;
}

u8 Test_DrawStyle()
{
	// Box of 3x3: corners, top, bottom, left, right
	static const u8 boxes[4][8] =
	{
		{ 0x18, 0x19, 0x1A, 0x1B, 0x17, 0x17, 0x16, 0x16 },
		{ 0x98, 0x99, 0x9A, 0x9B, 0x97, 0x97, 0x96, 0x96 },
		{ 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1C, 0x1D, 0x1D },
		{ 0x9F, 0x9F, 0x9F, 0x9F, 0x9F, 0x9F, 0x9F, 0x9F },
	};
	VDP_SetMode(VDP_MODE_SCREEN0);
	Print_SetTextFont(PRINT_DEFAULT_FONT, 1);
	PRINT_DATA.DrawChar = CaptureChar;
	g_TextLen = 0;
	Print_DrawBox(0, 0, 3, 3); // Simple line by default
	CHECK(1, IsDrawn(8, boxes[0]));
	for (u8 i = 0; i < 4; ++i)
	{
		Print_SetDrawStyle(i);
		g_TextLen = 0;
		Print_DrawBox(0, 0, 3, 3);
		CHECK(i + 2, IsDrawn(8, boxes[i]));
	}
	Print_SetDrawStyle(PRINT_DRAW_STYLE_LINE);
	return 0;
}

//=============================================================================
// PSG
//=============================================================================

u8 ReadPSG(u8 reg)
{
	DisableInterrupt();
	u8 val = PSG_GetRegister(reg);
	EnableInterrupt();
	return val;
}

u16 PlayNote(u8 chan, u8 note, u8 octave)
{
	DisableInterrupt();
	PSG_SetNote(chan, note, octave);
	#if (PSG_ACCESS == PSG_INDIRECT)
	PSG_Apply();
	#endif
	EnableInterrupt();
	return ReadPSG(chan * 2) + ((ReadPSG(chan * 2 + 1) & 0x0F) << 8);
}

u8 Test_SetNote()
{
	CHECK(1, PlayNote(PSG_CHANNEL_A, NOTE_A, 3) == 0x0FE); // 440 Hz
	CHECK(2, PlayNote(PSG_CHANNEL_B, NOTE_DO, 0) == 0xD5D);
	CHECK(3, PlayNote(PSG_CHANNEL_C, NOTE_SI, 7) == 0x00E);
	CHECK(4, ReadPSG(0) == 0xFE); // The other channels are kept
	CHECK(5, ReadPSG(2) == 0x5D);
	return 0;
}

//=============================================================================
// MAIN
//=============================================================================

const Test g_Tests[] =
{
	{ "Pawn action",    Test_PawnAction },
	{ "Get sprite",     Test_GetSprite },
	{ "Frame text",     Test_FrameText },
	{ "Frame bitmap",   Test_FrameBitmap },
	{ "Draw style",     Test_DrawStyle },
	{ "PSG_SetNote",    Test_SetNote },
};

void main()
{
	RunTests("MSXgl feature tests", g_Tests, numberof(g_Tests));
}
