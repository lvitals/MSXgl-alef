// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄▄                ▄▄      
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ▀█▄  ▄▀██ ▄█▄█ ██▀▄ ██  ▄███
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▄▄█▀ ▀▄██ ██ █ ██▀  ▀█▄ ▀█▄▄
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘                 ▀▀
//  Data un-compressor sample
//─────────────────────────────────────────────────────────────────────────────

//=============================================================================
// INCLUDES
//=============================================================================
#include "msxgl.h"
#include "dos.h"
#include "compress/zx0.h"
#include "compress/lz48.h"
#include "compress/bitbuster.h"
#include "compress/bitbuster2.h"
#include "compress/pletter.h"
#include "compress/rle0.h"
#include "compress/rle4.h"
#include "compress/rle8.h"

//=============================================================================
// DEFINES
//=============================================================================

#define IMAGE_X		(128-8)
#define IMAGE_Y		24
#define IMAGE_W		128
#define IMAGE_H		128

#define MENU_X		(8+4)
#define MENU_Y		(24+8+4)

// Data are unpacked to the page 2 of the VRAM (address 0x10000), then copied to the image
#define UNPACK_LOW	0x0000
#define UNPACK_HIGH	1
#define UNPACK_Y	512

// Callback signatures
typedef void (*toRAM)(const void* source, void* dest);
typedef void (*toVRAM)(const void* source, u16 destLow, u8 destHigh);

// Compress data table
struct Entry
{
	const c8* Name;
	const c8* File;
	toRAM     ToRAM;
	toVRAM    ToVRAM;
};

// Prototypes
void Raw_CopyToRAM(const void* source, void* dest);
void Raw_CopyToVRAM(const void* source, u16 destLow, u8 destHigh);

//=============================================================================
// READ-ONLY DATA
//=============================================================================

// Fonts
#include "font/font_mgl_sample8.h"

// Animation characters
const u8 g_ChrAnim[] = { '|', '\\', '-', '/' };

// Compressor name
const struct Entry g_Compressors[] =
{
	{ "Raw",        "DATA10  BIN", Raw_CopyToRAM,          Raw_CopyToVRAM },
	{ "RLEp",       "DATA10  RLE", (toRAM)RLEp_UnpackToRAM,       RLEp_UnpackToVRAM_128K },
	{ "RLE0",       "DATA10  RL0", RLE0_UnpackToRAM,       RLE0_UnpackToVRAM_128K },
	{ "RLE4",       "DATA10  RL4", RLE4_UnpackToRAM,       RLE4_UnpackToVRAM_128K },
	{ "RLE8",       "DATA10  RL8", RLE8_UnpackToRAM,       RLE8_UnpackToVRAM_128K },
	{ "ZX0",        "DATA10  ZX0", ZX0_UnpackToRAM,        ZX0_UnpackToVRAM_128K },
	{ "LZ48",       "DATA10  Z48", LZ48_UnpackToRAM,       LZ48_UnpackToVRAM_128K },
	{ "Bitbuster",  "DATA10  PCK", Bitbuster_UnpackToRAM,  Bitbuster_UnpackToVRAM_128K },
	{ "Bitbuster2", "DATA10  BB2", Bitbuster2_UnpackToRAM, Bitbuster2_UnpackToVRAM_128K },
	{ "Pletter",    "DATA10  PL5", Pletter_UnpackToRAM,    Pletter_UnpackToVRAM_128K },
};

//
u16 g_Compression;

//=============================================================================
// 
//=============================================================================
u8 g_UnpackBuffer[8*1024];
u8 g_LoadBuffer[65*128]; // RLE0 has no gain on this image: its data are larger than it

//=============================================================================
// HELPER FUNCTIONS
//=============================================================================

//-----------------------------------------------------------------------------
//
u16 Load(const c8* filename, u8* buffer)
{
	FCB file;

	// Open File
	Mem_Set(0, &file, sizeof(FCB));
	Mem_Copy(filename, &file.Name, 11);
	DOS_Open(&file);
	
	// Read file and copy content into VRAM
	for (u16 i = 0; i < file.Size; i += 128)
	{
		DOS_SetTransferAddr(buffer);
		DOS_SequentialRead(&file);
		buffer += 128;
	}
	DOS_Close(&file);
	return file.Size;
}

//-----------------------------------------------------------------------------
// Data without compression
void Raw_CopyToRAM(const void* source, void* dest)
{
	Mem_Copy(source, dest, sizeof(g_UnpackBuffer));
}

//-----------------------------------------------------------------------------
//
void Raw_CopyToVRAM(const void* source, u16 destLow, u8 destHigh)
{
	VDP_WriteVRAM(source, destLow, destHigh, sizeof(g_UnpackBuffer));
}

//-----------------------------------------------------------------------------
//
void LoadAndUnpack(u8 id, bool vram)
{
	VDP_SetSpriteUniColor(0, COLOR_LIGHT_RED);

	// Clean
	VDP_CommandHMMV(IMAGE_X, IMAGE_Y, IMAGE_W, IMAGE_H, 0x11);

	// Load
	const struct Entry* entry = &g_Compressors[id];
	u16 size = Load(entry->File, g_LoadBuffer);
	g_Compression = 100 - (size / 82);

	// Unpack and draw
	u16 time = g_JIFFY;
	if (vram)
	{
		entry->ToVRAM(g_LoadBuffer, UNPACK_LOW, UNPACK_HIGH);
		time = g_JIFFY - time;

		// Each line of the page 2 has two lines of the image
		for (u8 y = 0; y < IMAGE_H; ++y)
			VDP_CommandHMMM((y & 1) ? IMAGE_W : 0, UNPACK_Y + (y >> 1), IMAGE_X, IMAGE_Y + y, IMAGE_W, 1);
	}
	else
	{
		entry->ToRAM(g_LoadBuffer, g_UnpackBuffer);
		time = g_JIFFY - time;

		u8* src = g_UnpackBuffer;
		u16 dest = g_ScreenLayoutLow + (IMAGE_X/2) + (IMAGE_Y*128);
		for (u8 y = 0; y < IMAGE_H; ++y)
		{
			VDP_WriteVRAM(src, dest, 0, IMAGE_W/2);
			src += IMAGE_W/2;
			dest += 256/2;
		}
	}

	VDP_CommandHMMV(0, 128, 128-16, 24, 0x44);
	Print_SetPosition(0, (u8)(128+16));
	Print_DrawText(vram ? "To VRAM" : "To RAM");
	Print_SetPosition(0, 128);
	Print_DrawText("Time:");
	Print_DrawInt(time);
	Print_SetPosition(0, (u8)(128+8));
	Print_DrawText("Ratio:");
	Print_DrawInt(g_Compression);
	Print_DrawText("%");

	VDP_SetSpriteUniColor(0, COLOR_WHITE);
}

//-----------------------------------------------------------------------------
//
void DisplayPage()
{
	VDP_CommandHMMV(0, 0, 256, 212, 0x44);
	VDP_CommandHMMV(IMAGE_X, IMAGE_Y, IMAGE_W, IMAGE_H, 0x11);

	Print_SetPosition(0, 0);
	Print_DrawText("\x2\x3\x4\x5 COMPRESS SAMPLE");
	Draw_LineH(0, 255, 8+4, 0x0F, 0);
	
	Print_SetPosition(0, 24);
	Print_DrawText("Compressors:");

	for (u8 i = 0; i < numberof(g_Compressors); ++i)
	{
		Print_SetPosition(MENU_X, MENU_Y + (i * 8));
		Print_DrawText(g_Compressors[i].Name);
	}

	Draw_Box(IMAGE_X - 2, IMAGE_Y - 2, (u8)(IMAGE_X + IMAGE_W + 1), (u8)(IMAGE_Y + IMAGE_H + 1), 0x0F, 0);

	Draw_LineH(0, 255, (u8)(212-8-4), 0x0F, 0);
	Print_SetPosition(0, (u8)(212-8));
	Print_DrawText("\x82:Select \x83:To RAM RET:To VRAM");
}

//=============================================================================
// MAIN LOOP
//=============================================================================

//-----------------------------------------------------------------------------
// Program entry point
void main()
{
	// Init VDP
	VDP_SetMode(VDP_MODE_SCREEN5);
	VDP_SetColor(0x4);

	// Init font
	Print_SetBitmapFont(g_Font_MGL_Sample8);
	
	// Init sprite
	VDP_SetSpriteFlag(VDP_SPRITE_SIZE_8 + VDP_SPRITE_SCALE_1);
	VDP_LoadSpritePattern(g_Font_MGL_Sample8 + 4, 0, g_Font_MGL_Sample8[3] - g_Font_MGL_Sample8[2]);
	VDP_SetSpriteExUniColor(0, 2, MENU_Y - 1, '\x80', COLOR_WHITE);
	VDP_DisableSpritesFrom(1);

	DisplayPage();
	
	u8 compId = 0;
	u8 count = 0;
	u8 prevRow8 = 0xFF;
	bool prevRet = FALSE;
	while (!Keyboard_IsKeyPressed(KEY_ESC))
	{
		Halt();

		VDP_SetSpritePositionY(0, MENU_Y - 1 + compId * 8);
		
		Print_SetPosition(256-8, 0);
		Print_DrawChar(g_ChrAnim[count++ & 0x03]);

		// Handle input
		u8 row8 = Keyboard_Read(8);
		if (IS_KEY_PRESSED(row8, KEY_UP) && !IS_KEY_PRESSED(prevRow8, KEY_UP))
		{
			if (compId == 0)
				compId = numberof(g_Compressors) - 1;
			else
				compId--;
		}
		else if (IS_KEY_PRESSED(row8, KEY_DOWN) && !IS_KEY_PRESSED(prevRow8, KEY_DOWN))
		{
			if (compId == numberof(g_Compressors) - 1)
				compId = 0;
			else
				compId++;
		}
		if (IS_KEY_PRESSED(row8, KEY_SPACE) && !IS_KEY_PRESSED(prevRow8, KEY_SPACE))
		{
			LoadAndUnpack(compId, FALSE);
		}
		bool ret = Keyboard_IsKeyPressed(KEY_RET);
		if (ret && !prevRet)
		{
			LoadAndUnpack(compId, TRUE);
		}

		prevRow8 = row8;
		prevRet = ret;
	}

	BIOS_Exit(0);
}