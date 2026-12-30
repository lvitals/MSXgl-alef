// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄▄                ▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ▀█▄  ▄▀██ ▄█▄█ ██▀▄ ██  ▄███
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▄▄█▀ ▀▄██ ██ █ ██▀  ▀█▄ ▀█▄▄
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘                 ▀▀
//  Cinematic sample: MGC player with text, sprites, music and a video
//─────────────────────────────────────────────────────────────────────────────
// The music and the video are in segments of the ROM. Space or the trigger
// starts the cinematic again.
//─────────────────────────────────────────────────────────────────────────────

//=============================================================================
// INCLUDES
//=============================================================================
#include "msxgl.h"
#include "mgc/mgc_player.h"
#include "vgm/lvgm_player.h"
#include "psg.h"
// The segments of the files
#include "s_cine_rawdef.h"
// Font data
#include "font/font_mgl_sample6.h"

//=============================================================================
// DEFINES
//=============================================================================

// The segments are seen in the bank 3
#define DATA_BANK					3
#define DATA_ADDR					0xA000

//=============================================================================
// READ-ONLY DATA
//=============================================================================

const c8 g_TextIntro[] = "FAR AWAY,\f\x1E" " BEYOND THE\nLAST STAR OF THE MAPS,\f\x1E" "\n\nA SMALL WORLD TURNS\nIN THE DARK\f\x0F" ".\f\x0F" ".\f\x0F" ".";
const c8 g_TextVideo[] = "PLANET MSX";
const c8 g_TextEnd[] = "MADE WITH MSXgl";

// Comet: 16x16 sprite
const u8 g_Comet[32] =
{
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0x1F, 0x1F, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x18, 0x7C, 0xFE, 0xFF, 0xFF, 0xFE, 0x7C, 0x18, 0x00, 0x00, 0x00, 0x00,
};

// Colors 0 to 15: 0RRR0BBB 00000GGG
#define RGB(r, g, b)				((r) << 4) | (b), (g)
const u8 g_Palette[] =
{
	RGB(0,0,0), RGB(0,0,0), RGB(1,1,3), RGB(2,2,5), RGB(3,3,7), RGB(1,3,7), RGB(5,2,1), RGB(2,5,7),
	RGB(7,2,1), RGB(7,4,3), RGB(6,5,1), RGB(7,6,3), RGB(1,4,2), RGB(5,2,5), RGB(5,5,5), RGB(7,7,7)
};

enum { ASSET_PALETTE, ASSET_WHITE, ASSET_FONT, ASSET_BITMAP_FONT, ASSET_COMET, ASSET_INTRO, ASSET_TITLE, ASSET_END, ASSET_MUSIC, ASSET_VIDEO };

// The data of the main segments are always visible: any segment is good for them
#define MAIN(type)					(MGC_ASSET_LOC_ABSOLUTE | (type)), 0
const MGC_Asset g_Assets[] =
{
	{ MAIN(MGC_ASSET_TYPE_PALETTE), g_Palette, sizeof(g_Palette) },
	{ MAIN(MGC_ASSET_TYPE_PALETTE), g_Palette + 15 * 2, MGC_ASSET_SIZE(1, 15) }, // One color, the 15
	{ MAIN(MGC_ASSET_TYPE_FONT), g_Font_MGL_Sample6, MGC_FONT_TILE },
	{ MAIN(MGC_ASSET_TYPE_FONT), g_Font_MGL_Sample6, MGC_FONT_BITMAP },
	{ MAIN(MGC_ASSET_TYPE_SPRT_PAT), g_Comet, sizeof(g_Comet) },
	{ MAIN(MGC_ASSET_TYPE_TEXT), (const u8*)g_TextIntro, 0 },
	{ MAIN(MGC_ASSET_TYPE_TEXT), (const u8*)g_TextVideo, 0 },
	{ MAIN(MGC_ASSET_TYPE_TEXT), (const u8*)g_TextEnd, 0 },
	{ MGC_ASSET_LOC_ABSOLUTE | MGC_ASSET_TYPE_MUSIC, GOEMON_LVM_SEG, (const u8*)(DATA_ADDR + GOEMON_LVM_REL), GOEMON_LVM_SIZE },
	{ MGC_ASSET_LOC_ABSOLUTE | MGC_ASSET_TYPE_MOVIE, PLANET_BIN_SEG, (const u8*)(DATA_ADDR + PLANET_BIN_REL), 0 },
};

const MGC_Header g_Header = MGC_HEADER(MGC_OPTION_SEG_8K | MGC_OPTION_SKIP | MGC_OPTION_LOOP | MGC_OPTION_VDP_V9938, numberof(g_Assets));

// A star: the '.' of the font, whose character 0 is the tile 1
#define STAR(x, y)					MGC_OP_TILE_SET, (x), (y), 1 + '.'

const u8 g_Commands[] =
{
	// The sky
	MGC_OP_SCR_DISABLE,
	MGC_OP_SCR_MODE, VDP_MODE_SCREEN4,
	MGC_OP_SCR_COLOR, 1,
	MGC_OP_SCR_CLEAR,
	MGC_OP_PAL_SET_FULL, ASSET_PALETTE,
	MGC_OP_PRINT_LOAD, ASSET_FONT, 1,
	MGC_OP_PRINT_COLOR, 0xF1,
	MGC_OP_SPRITE_FLAG, VDP_SPRITE_SIZE_16,
	MGC_OP_SPRITE_LOAD, ASSET_COMET, 0,
	MGC_OP_SPRITE_SET2, 0, 0, 24, 0, 11,
	MGC_OP_SPRITE_HIDE_ALL, 1,
	STAR(3, 2), STAR(12, 1), STAR(22, 4), STAR(28, 2), STAR(7, 5), STAR(17, 7), STAR(30, 9),
	STAR(1, 11), STAR(5, 19), STAR(14, 21), STAR(25, 20), STAR(29, 16), STAR(20, 23), STAR(2, 22),
	MGC_OP_SPRITE_ENABLE,
	MGC_OP_SCR_ENABLE,
	MGC_OP_MUSIC_PLAY, ASSET_MUSIC,

	// The comet flies while the text is written
	MGC_OP_SPRITE_MOVE, 220, 0, MGC_DELTA(17), MGC_DELTA(3),
	MGC_OP_WAIT8, 60,
	MGC_OP_PRINT_FRAME, 4, 11, 26, 8,
	MGC_OP_PRINT_TXT_SEQ, ASSET_INTRO, 4,
	MGC_OP_WAIT_TASK, MGC_TASK_SPRITE_MOVE,
	MGC_OP_SPRITE_HIDE, 0,
	MGC_OP_WAIT_ALL_TASK,
	MGC_OP_WAIT8, 90,
	MGC_OP_PAL_FADE_BLACK, 6,
	MGC_OP_WAIT_TASK, MGC_TASK_PALETTE_FADE,

	// The video has its palette
	MGC_OP_SCR_DISABLE,
	MGC_OP_SCR_MODE, VDP_MODE_SCREEN5,
	MGC_OP_SCR_COLOR, 0,
	MGC_OP_SPRITE_DISABLE,
	MGC_OP_SCR_CLEAR,
	MGC_OP_PAL_SET_PART, ASSET_WHITE,
	MGC_OP_PRINT_FRAME, 0, 0, 0, 0, // The whole screen
	MGC_OP_PRINT_LOAD, ASSET_BITMAP_FONT, 0,
	MGC_OP_PRINT_COLOR, 0xF0,
	MGC_OP_SCR_ENABLE,
	MGC_OP_MOVIE_PLAY, ASSET_VIDEO,
	MGC_OP_PRINT_POS, 98, 160,
	MGC_OP_PRINT_TXT_SEQ, ASSET_TITLE, 8,
	MGC_OP_WAIT_TASK, MGC_TASK_MOVIE_PLAY,
	MGC_OP_MOVIE_PLAY, ASSET_VIDEO,
	MGC_OP_WAIT_TASK, MGC_TASK_MOVIE_PLAY,
	MGC_OP_PRINT_POS, 83, 180,
	MGC_OP_PRINT_TXT_SEQ, ASSET_END, 4,
	MGC_OP_MOVIE_PLAY, ASSET_VIDEO,
	MGC_OP_WAIT_ALL_TASK,
	MGC_OP_WAIT8, 60,
	MGC_OP_MUSIC_STOP,
	MGC_OP_END
};

//=============================================================================
// FUNCTIONS
//=============================================================================

//-----------------------------------------------------------------------------
// Set the segment of the data, and return the previous one
u16 SetDataSegment(u16 seg)
{
	u16 prev = GET_BANK_SEGMENT(DATA_BANK);
	SET_BANK_SEGMENT(DATA_BANK, (u8)seg);
	return prev;
}

//-----------------------------------------------------------------------------
// The music player
void PlayMusic(const void* data) { LVGM_Play(data, TRUE); }
void StopMusic() { LVGM_Stop(); PSG_Apply(); }
void UpdateMusic() { LVGM_Decode(); PSG_Apply(); }

const MGC_Audio g_Audio = { PlayMusic, StopMusic, UpdateMusic, NULL, NULL, NULL, NULL };

//-----------------------------------------------------------------------------
// H_TIMI interrupt hook
void VBlankHook()
{
	MGC_InterruptHandler();
}

//-----------------------------------------------------------------------------
// Program entry point
void main()
{
	MGC_SetSegmentCallback(SetDataSegment);
	MGC_SetAudio(&g_Audio);
	MGC_InitializeEx(&g_Header, g_Assets, g_Commands);

	Bios_SetHookCallback(H_TIMI, VBlankHook);
	VDP_EnableVBlank(TRUE);

	bool wasPressed = FALSE;
	while (1)
	{
		Halt();
		MGC_Update();

		bool pressed = IS_KEY_PRESSED(Keyboard_Read(KEY_ROW(KEY_SPACE)), KEY_SPACE)
			|| IS_JOY_PRESSED(Joystick_Read(JOY_PORT_1), JOY_INPUT_TRIGGER_A);
		if (pressed && !wasPressed && MGC_IsSkipable())
			MGC_InitializeEx(&g_Header, g_Assets, g_Commands);
		wasPressed = pressed;
	}
}
