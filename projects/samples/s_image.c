// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄▄                ▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ▀█▄  ▄▀██ ▄█▄█ ██▀▄ ██  ▄███
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▄▄█▀ ▀▄██ ██ █ ██▀  ▀█▄ ▀█▄▄
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘                 ▀▀
//  Image sample: PNG converted by msximg for several screen modes
//─────────────────────────────────────────────────────────────────────────────
// The rules of s_image.mk make the images from datasrc/img: packed with ZX0,
// and the one of SCREEN 12 cut into parts for the segments of the ROM. Space or
// the trigger shows the next one.
//─────────────────────────────────────────────────────────────────────────────

//=============================================================================
// INCLUDES
//=============================================================================
#include "msxgl.h"
#include "compress/zx0.h"
// The segment of each file, and the unpacked data that it has
#include "s_image_rawdef.h"
#include "sc12_def.h"

//=============================================================================
// DEFINES
//=============================================================================

// The segments are seen in the bank 1
#define BANK_ADDR					0x8000

#define SHOW_TIME					(60 * 4)

// VRAM of the two frames of GM2i
#define GM2I_PATTERN1				0x0000
#define GM2I_NAMES					0x1800
#define GM2I_COLOR1					0x2000
#define GM2I_PATTERN2				0x4000
#define GM2I_COLOR2					0x6000

typedef void (*ShowCB)();

//=============================================================================
// VARIABLES
//=============================================================================

// The image has two frames
bool g_TwoFrames;

//=============================================================================
// FUNCTIONS
//=============================================================================

//-----------------------------------------------------------------------------
// Set the mode, the display disabled until the image is there
void SetMode(u8 mode)
{
	VDP_SetMode(mode);
	VDP_EnableDisplay(FALSE);
}

//-----------------------------------------------------------------------------
// Unpack a file of the ROM to the VRAM
void Unpack(u8 seg, u16 rel, u16 low, u8 high)
{
	SET_BANK_SEGMENT(1, seg);
	ZX0_UnpackToVRAM_128K((const void*)(BANK_ADDR + rel), low, high);
}
#define UNPACK(file, low, high)		Unpack(file##_SEG, file##_REL, low, high)

//-----------------------------------------------------------------------------
// Set the palette of an image
void SetPalette(u8 seg, u16 rel)
{
	SET_BANK_SEGMENT(1, seg);
	VDP_SetPalette((const u8*)(BANK_ADDR + rel));
}

//-----------------------------------------------------------------------------
// SCREEN 2: each third of the screen has its patterns and its colors
void ShowGM2()
{
	SetMode(VDP_MODE_SCREEN2);
	VDP_SetMSX1Palette();
	UNPACK(GM2_NAMES_BIN,     VDP_G2_ADDR_NT, 0);
	UNPACK(GM2_PATTERNS0_BIN, VDP_G2_ADDR_PT, 0);
	UNPACK(GM2_PATTERNS1_BIN, VDP_G2_ADDR_PT + 0x0800, 0);
	UNPACK(GM2_PATTERNS2_BIN, VDP_G2_ADDR_PT + 0x1000, 0);
	UNPACK(GM2_COLORS0_BIN,   VDP_G2_ADDR_CT, 0);
	UNPACK(GM2_COLORS1_BIN,   VDP_G2_ADDR_CT + 0x0800, 0);
	UNPACK(GM2_COLORS2_BIN,   VDP_G2_ADDR_CT + 0x1000, 0);
}

//-----------------------------------------------------------------------------
// SCREEN 2, two frames shown in turn: their colors mix
void ShowGM2i()
{
	SetMode(VDP_MODE_SCREEN2);
	VDP_SetMSX1Palette();
	UNPACK(GM2I_NAMES_BIN,    GM2I_NAMES, 0);
	UNPACK(GM2I_PATTERN1_BIN, GM2I_PATTERN1, 0);
	UNPACK(GM2I_COLOR1_BIN,   GM2I_COLOR1, 0);
	UNPACK(GM2I_PATTERN2_BIN, GM2I_PATTERN2, 0);
	UNPACK(GM2I_COLOR2_BIN,   GM2I_COLOR2, 0);
	VDP_SetLayoutTable(GM2I_NAMES);
	g_TwoFrames = TRUE;
}

//-----------------------------------------------------------------------------
// SCREEN 3
void ShowMC()
{
	SetMode(VDP_MODE_SCREEN3);
	VDP_SetMSX1Palette();
	UNPACK(MC_NAMES_BIN,    VDP_MC_ADDR_NT, 0);
	UNPACK(MC_PATTERNS_BIN, VDP_MC_ADDR_PT, 0);
}

//-----------------------------------------------------------------------------
// SCREEN 5, with a palette made from the image
void ShowSC5()
{
	SetMode(VDP_MODE_SCREEN5);
	SetPalette(SC5_PALETTE_BIN_SEG, SC5_PALETTE_BIN_REL);
	UNPACK(SC5_BIN, 0, 0);
}

//-----------------------------------------------------------------------------
// SCREEN 12: 54 KB, in parts that go to different segments
void ShowSC12()
{
	SetMode(VDP_MODE_SCREEN12);
	VDP_SetMSX1Palette();
	UNPACK(SC12_0_BIN, SC12_0_FROM, 0);
	UNPACK(SC12_1_BIN, SC12_1_FROM, 0);
	#if defined(SC12_2_FROM)
		#error "s_image: SCREEN 12 has more parts"
	#endif
}

const ShowCB g_Shows[] = { ShowGM2, ShowGM2i, ShowMC, ShowSC5, ShowSC12 };

//-----------------------------------------------------------------------------
// Show the frames of the image until its time ends, or a key
void Wait()
{
	bool ready = FALSE; // The key was released
	for (u16 i = 0; i < SHOW_TIME; ++i)
	{
		Halt();
		if (g_TwoFrames)
		{
			VDP_SetPatternTable(i & 1 ? GM2I_PATTERN2 : GM2I_PATTERN1);
			VDP_SetColorTable(i & 1 ? GM2I_COLOR2 : GM2I_COLOR1);
		}
		bool pressed = IS_KEY_PRESSED(Keyboard_Read(KEY_ROW(KEY_SPACE)), KEY_SPACE)
			|| IS_JOY_PRESSED(Joystick_Read(JOY_PORT_1), JOY_INPUT_TRIGGER_A);
		if (ready && pressed)
			return;
		if (!pressed)
			ready = TRUE;
	}
}

//-----------------------------------------------------------------------------
// Program entry point
void main()
{
	u8 show = 0;
	while (1)
	{
		VDP_EnableDisplay(FALSE);
		VDP_SetColor(0); // The color 0 of all the palettes is black
		g_TwoFrames = FALSE;
		g_Shows[show]();
		VDP_DisableSprite();
		VDP_EnableDisplay(TRUE);
		Wait();
		if (++show == numberof(g_Shows))
			show = 0;
	}
}
