// Tests of the MGV video player and of the MGC cinematic player. The frames of
// the screen are simulated: the tests call the functions of the interruption
// handler. The music player and the segments are simulated too.
#include "msxgl.h"
#define TESTS_DONE()				VDP_SetPaletteEntry(15, 0x0777) // The palette is black after the tests
#include "../test.h"
#include "memory.h"
#include "mgv/mgv_player.h"
#include "mgc/mgc_player.h"

#define VRAM_FILL					0xEE

//=============================================================================
// MGV
//=============================================================================

#if (MGV_USE_DOUBLE_BUFFER)
	#define FLAG_BUFFER				MGV_DOUBLE_BUFFER
	#define FIRST_PAGE				0x8000
#else
	#define FLAG_BUFFER				0
	#define FIRST_PAGE				0x0000
#endif
#define HEADER(replay)				'M', 'G', 'V', MGV_VERSION | MGV_SEGMENT_16K | MGV_IMAGE_HEADER | FLAG_BUFFER, \
									MGV_SCR_BPP_4 | MGV_SCR_MODE_BITMAP, (replay), 0, 128
#define N8(n)						1 + n, 2 + n, 3 + n, 4 + n, 5 + n, 6 + n, 7 + n, 8 + n
#define N32(n)						N8(n), N8(n + 8), N8(n + 16), N8(n + 24)
#define N64(n)						N32(n), N32(n + 32)
#define N256						N64(0), N64(64), N64(128), N64(192)

u8 g_Event;
u8 g_EventNum;
const u8* g_JumpTo;

void VideoEvent(u8 event)
{
	g_Event = event;
	g_EventNum++;
	VDP_Poke(0x77, 0xFF00, 0); // It changes the VRAM address
	if (event == MGV_CMD_END_SEGMENT)
		MGV_Jump(g_JumpTo);
}

const u8 g_VideoShort[] = { 'M', 'G', 'V', MGV_VERSION | FLAG_BUFFER, 0x41, 0x55, MGV_CMD_END_FRAME, MGV_CMD_END_VIDEO };

u8 Test_VideoHeader()
{
	Mem_Copy(g_VideoShort, g_Buffer, sizeof(g_VideoShort));
	CHECK(1, MGV_Play(g_Buffer));
	CHECK(2, MGV_IsPlaying());
	CHECK(3, MGV_GetHeaderType() == MGV_HEADER_SHORT);
	CHECK(4, MGV_GetSegmentSize() == 8);
	g_Buffer[2] = 'X';
	CHECK(5, !MGV_Play(g_Buffer) && !MGV_IsPlaying());
	g_Buffer[2] = 'V';
	g_Buffer[3] = 0 | FLAG_BUFFER; // Version 0
	CHECK(6, !MGV_Play(g_Buffer));
	g_Buffer[3] = (MGV_VERSION | FLAG_BUFFER) ^ MGV_DOUBLE_BUFFER;
	CHECK(7, !MGV_Play(g_Buffer) && !MGV_IsPlaying());
	return 0;
}

// Each command, with the changes of the 16 KB blocks of the VRAM
const u8 g_VideoCommands[] =
{
	HEADER(MGV_FREQ_60HZ | 2),
	0x83, 1, 2, 3,					// 0000 copy 3
	0x05,							// 0003 skip 5
	0x4A, 0x11,						// 0008 fill 10
	0x7F, 0x12,						// 0012 fill 63
	0xE0, 200,						// 0051 skip 200
	0xE1, 255, 0x22,				// 0119 fill 255
	0xE2, 64, N64(0),				// 0218 copy 64
	0xE4, 0x98, 0x3D,				// 0258 skip 0x3D98
	0x80 + 32, N32(100),			// 3FF0 copy 32: to 4010
	0x04,							// 4010 skip 4
	0x81, 0x33,						// 4014 copy 1
	0xE5, 0xE8, 0x03, 0x44,			// 4015 fill 1000
	0xE5, 0x00, 0x02, 0x45,			// 43FD fill 512
	0xE6, 0x2C, 0x01, N256, N32(0), 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, // 45FD copy 300
	0xE4, 0x57, 0x38,				// 4729 skip 0x3857
	0xE5, 0x60, 0x00, 0x55,			// 7F80 fill 96: to 7FE0
	MGV_CMD_END_FRAME,
	0xE4, 0xF0, 0x3F,				// 0000 skip to 3FF0
	0x3F,							// 3FF0 skip 63: to 402F
	0x81, 0x66,						// 402F copy 1
	0xE0, 255,						// 4030 skip 255
	0xE1, 1, 0x67,					// 412F fill 1
	0xE6, 0x00, 0x01, N256,			// 4130 copy 256
	0xE1, 1, 0x68,					// 4230 fill 1
	MGV_CMD_END_FRAME,
	MGV_CMD_END_VIDEO,
};

u8 g_Read[320];

bool IsEqual(u16 addr, const u8* data, u16 size)
{
	VDP_ReadVRAM(addr + FIRST_PAGE, 0, g_Read, size);
	for (u16 i = 0; i < size; ++i)
		if (g_Read[i] != data[i])
			return FALSE;
	return TRUE;
}

bool IsFilled(u16 addr, u16 size, u8 val)
{
	return IsVRAMFilled(addr + FIRST_PAGE, 0, size, val);
}

// The interruption of some frames (the handler does not expect another one)
void VideoFrames(u8 num)
{
	DisableInterrupt();
	loop (i, num)
		MGV_VBlankHandler();
	EnableInterrupt();
}

u8 Test_VideoCommands()
{
	const u8* data = g_VideoCommands + 8;
	VDP_SetMode(VDP_MODE_SCREEN5);
	VDP_FillVRAM(VRAM_FILL, 0x0000, 0, 0x0000);
	MGV_Initialize(VideoEvent);
	CHECK(1, MGV_Play(g_VideoCommands));
	CHECK(2, MGV_GetHeaderType() == MGV_HEADER_FULL && MGV_GetSegmentSize() == 16);
	CHECK(3, !MGV_IsLooping());
	MGV_Decode();
	CHECK(4, IsEqual(0x0000, data + 1, 3));
	CHECK(5, IsFilled(0x0003, 5, VRAM_FILL));
	CHECK(6, IsFilled(0x0008, 10, 0x11));
	CHECK(7, IsFilled(0x0012, 63, 0x12));
	CHECK(8, IsFilled(0x0051, 200, VRAM_FILL));
	CHECK(9, IsFilled(0x0119, 255, 0x22));
	CHECK(10, IsEqual(0x0218, data + 16, 64));
	CHECK(11, IsFilled(0x0258, 0x3D98, VRAM_FILL));
	CHECK(12, IsEqual(0x3FF0, data + 84, 32));
	CHECK(13, IsFilled(0x4010, 4, VRAM_FILL));
	CHECK(14, IsFilled(0x4014, 1, 0x33));
	CHECK(15, IsFilled(0x4015, 1000, 0x44));
	CHECK(16, IsFilled(0x43FD, 512, 0x45));
	CHECK(17, IsEqual(0x45FD, data + 130, 300));
	CHECK(18, IsFilled(0x4729, 0x3857, VRAM_FILL));
	CHECK(19, IsFilled(0x7F80, 0x60, 0x55));
	CHECK(20, IsFilled(0x7FE0, 0x20, VRAM_FILL));

	#if (MGV_USE_DOUBLE_BUFFER)
	// The next frame goes to the page 0, once the page 1 is shown
	CHECK(21, IsVRAMFilled(0x0000, 0, 0x8000, VRAM_FILL));
	CHECK(22, g_VDP_REGSAV[2] == 0x1F);
	VideoFrames(1);
	CHECK(23, g_VDP_REGSAV[2] == 0x3F);
	MGV_Decode();
	CHECK(24, IsVRAMFilled(0x402F, 0, 1, 0x66));
	CHECK(25, IsFilled(0x402F, 1, 0x44)); // The page 1 is the same
	VideoFrames(1);
	CHECK(26, g_VDP_REGSAV[2] == 0x3F); // Shown for 2 frames
	VideoFrames(1);
	CHECK(27, g_VDP_REGSAV[2] == 0x1F);
	#else
	// The next frame waits for the time of this one
	MGV_Decode();
	VideoFrames(1);
	MGV_Decode();
	CHECK(21, IsFilled(0x402F, 1, 0x44));
	VideoFrames(1);
	MGV_Decode();
	CHECK(22, IsFilled(0x4015, 26, 0x44));
	CHECK(23, IsFilled(0x402F, 1, 0x66));
	CHECK(24, IsFilled(0x4030, 255, 0x44));
	CHECK(25, IsFilled(0x412F, 1, 0x67));
	CHECK(26, IsEqual(0x4130, data + 130, 256));
	CHECK(27, IsFilled(0x4230, 1, 0x68));
	CHECK(28, IsFilled(0x4231, 100, 0x44));
	VideoFrames(2);
	#endif
	CHECK(30, MGV_IsPlaying());
	MGV_Decode();
	CHECK(31, !MGV_IsPlaying());
	return 0;
}

const u8 g_VideoEvents[] =
{
	HEADER(MGV_FREQ_60HZ | MGV_LOOP | 1),
	0x82, 1, 2,
	MGV_CMD_EVENT, 0x23,
	0x82, 3, 4,						// After the VRAM address changed by the callback
	MGV_CMD_END_SEGMENT,
	0xFF, 0xFF,
};
const u8 g_VideoSegment[] =
{
	0x82, 5, 6,
	MGV_CMD_END_FRAME_PAL_N, 14, 2, 0x12, 0x03, 0x45, 0x06,
	0x81, 9,
	MGV_CMD_END_FRAME_PAL, 0x00, 0, 0x11, 1, 0x22, 2, 0x33, 3, 0x44, 4, 0x55, 5, 0x66, 6, 0x77, 7,
		0x00, 0, 0x11, 1, 0x22, 2, 0x33, 3, 0x44, 4, 0x55, 5, 0x66, 6, 0x77, 7,
	MGV_CMD_END_VIDEO,
};

u8 Test_VideoEvents()
{
	const u8 bytes[] = { 1, 2, 3, 4, 5, 6 };
	VDP_FillVRAM(VRAM_FILL, 0x0000, 0, 0x0000);
	g_EventNum = 0;
	g_JumpTo = g_VideoSegment;
	CHECK(1, MGV_Play(g_VideoEvents));
	CHECK(2, MGV_IsLooping());
	MGV_Decode();
	CHECK(3, g_EventNum == 2 && g_Event == MGV_CMD_END_SEGMENT);
	CHECK(4, IsEqual(0, bytes, 6));
	CHECK(5, IsFilled(6, 100, VRAM_FILL));
	CHECK(6, g_MGV_Pointer == g_VideoSegment + 3); // The palette is read by the handler
	VideoFrames(1);
	CHECK(7, g_MGV_Pointer == g_VideoSegment + 10);
	MGV_Decode();
	CHECK(8, IsVRAMFilled(0, 0, 1, 9));
	CHECK(9, g_MGV_Pointer == g_VideoSegment + 12);
	VideoFrames(1);
	CHECK(10, g_MGV_Pointer == g_VideoSegment + 45);
	MGV_Decode(); // Loop
	CHECK(11, g_EventNum == 5); // End of video, event, segment
	CHECK(12, MGV_IsPlaying() && IsEqual(0, bytes, 6));
	MGV_Stop();
	MGV_Decode();
	VideoFrames(1);
	CHECK(13, g_MGV_Pointer == g_VideoSegment + 3);
	return 0;
}

//=============================================================================
// MGC
//=============================================================================

u16  g_Seg;						// Segment in the bank of the data
u8   g_Log[32];					// Calls of the music player: the segment and the function
u8   g_LogLen;
u8   g_Update;
u8   g_VolumeSet;
const void* g_MusicData;
bool g_Answer;					// Value returned by the event callback
u8   g_LastEvent;

u16 SetSegment(u16 seg)
{
	u16 prev = g_Seg;
	g_Seg = seg;
	return prev;
}
void Log(u8 func)
{
	if (g_LogLen < sizeof(g_Log))
		g_Log[g_LogLen++] = (u8)(g_Seg << 4) | func;
}
void PlayMusic(const void* data)	{ g_MusicData = data; Log(1); }
void StopMusic()					{ Log(2); }
void UpdateMusic()					{ g_Update = g_Seg; }
void InitSFX(const void* data)		{ data; Log(3); }
void PlaySFX(u8 index)				{ Log(8 + index); }
void SetVolume(u8 volume)			{ g_VolumeSet = volume; }
const MGC_Audio g_Audio = { PlayMusic, StopMusic, UpdateMusic, InitSFX, PlaySFX, NULL, SetVolume };

bool CineEvent(u8 event)
{
	g_LastEvent = event;
	return g_Answer;
}

const u8 g_Pattern[16] = { N8(0), N8(8) };
const u8 g_Layout[6] = { 1, 2, 3, 4, 5, 6 };
const u8 g_Colors[4] = { 0x71, 0x06, 0x04, 0x02 };
// 256 bytes of 0x5A, in Pletter
#define PACKED_SIZE					256
const u8 g_Packed[] = { 0x1F, 0x5A, 0xFF, 0x9F, 0x00, 0xFF, 0xFF, 0xFF, 0xF8 };

// A frame of the cinematic; the segment must not be changed by the handler
bool CineFrame(u8 num)
{
	bool ok = TRUE;
	loop (i, num)
	{
		MGC_Update();
		u16 seg = g_Seg;
		DisableInterrupt();
		MGC_InterruptHandler();
		EnableInterrupt();
		if (g_Seg != seg)
			ok = FALSE;
	}
	return ok;
}

bool CineStart(const void* data)
{
	g_LogLen = 0;
	g_LastEvent = 0;
	g_Answer = FALSE;
	g_Seg = 0;
	MGC_SetSegmentCallback(SetSegment);
	MGC_SetEventCallback(CineEvent);
	MGC_SetAudio(&g_Audio);
	return MGC_Initialize(data);
}

MGC_DATA(g_CineTile, 3, 64) =
{
	MGC_HEADER(0, 3),
	{
		{ MGC_ASSET_LOC_ABSOLUTE | MGC_ASSET_TYPE_TILE_PAT, 2, g_Pattern, 16 },
		{ MGC_ASSET_LOC_ABSOLUTE | MGC_ASSET_TYPE_TILE_LAY, 3, g_Layout, MGC_ASSET_SIZE(3, 2) },
		{ MGC_ASSET_LOC_EMBEDDED | MGC_ASSET_TYPE_TILE_PAT, 0, (const u8*)(6 + 3 * 6), 4 },
	},
	{
		MGC_OP_EVENT, 0x12, MGC_OP_WAIT4, // The first bytes: the embedded asset
		MGC_OP_SCR_DISABLE,
		MGC_OP_SCR_MODE, VDP_MODE_SCREEN4,
		MGC_OP_SCR_CLEAR,
		MGC_OP_TILE_PATTERN, 0, 2,
		MGC_OP_TILE_PAT_BANK, 0, 4, 0b110,
		MGC_OP_TILE_COLOR_BANK, 2, 1, 0b001,
		MGC_OP_TILE_CLEAR, 9,
		MGC_OP_TILE_DRAW, 1, 30, 22,
		MGC_OP_TILE_SET, 5, 6, 0x44,
		MGC_OP_TILE_FILL, 1, 1, 3, 2, 0x55,
		MGC_OP_PRINT_FRAME, 1, 1, 1, 1, // Not there without PRINT_USE_FRAME: its values are skipped
		MGC_OP_WAIT8, 2,
		MGC_OP_WAIT16, MGC_16B(258),
		MGC_OP_END
	}
};

bool IsVRAM(u16 addr, const u8* data, u8 size)
{
	VDP_ReadVRAM(addr, 0, g_Read, size);
	loop (i, size)
		if (g_Read[i] != data[i])
			return FALSE;
	return TRUE;
}

u8 Test_CineTile()
{
	CHECK(1, !CineStart(g_Pattern) && !MGC_IsPlaying());
	CHECK(2, CineStart(&g_CineTile) && MGC_IsPlaying());
	CineFrame(1);
	CHECK(3, g_LastEvent == 0x12);
	CineFrame(1); // End of WAIT4 0: 1 frame
	u16 pat = g_ScreenPatternLow, name = g_ScreenLayoutLow;
	CHECK(4, IsVRAM(pat + 16, g_Pattern, 16));
	CHECK(5, IsVRAM(pat + 0x0800 + 32, g_Pattern, 16));
	CHECK(6, IsVRAM(pat + 0x1000 + 32, g_Pattern, 16));
	CHECK(7, IsVRAMFilled(pat + 32, 0, 16, 0));
	CHECK(8, IsVRAM(g_ScreenColorLow + 8, g_CineTile.Data, 4));
	CHECK(9, IsVRAM(name + 22 * 32 + 30, g_Layout, 2));
	CHECK(10, IsVRAM(name + 23 * 32 + 30, g_Layout + 3, 2));
	CHECK(11, IsVRAMFilled(name + 6 * 32 + 5, 0, 1, 0x44));
	CHECK(12, IsVRAMFilled(name + 33, 0, 3, 0x55) && IsVRAMFilled(name + 65, 0, 3, 0x55));
	CHECK(13, IsVRAMFilled(name + 36, 0, 29, 9) && IsVRAMFilled(name, 0, 33, 9));
	CineFrame(3);
	CHECK(14, MGC_IsPlaying() && g_MGC_Wait == 258);
	CineFrame(200);
	CineFrame(58);
	CHECK(15, MGC_IsPlaying() && g_LastEvent == 0x12);
	CineFrame(1);
	CHECK(16, !MGC_IsPlaying() && g_LastEvent == MGC_EVENT_END);
	return 0;
}

MGC_DATA(g_CineFlow, 1, 19) =
{
	MGC_HEADER(MGC_OPTION_LOOP | MGC_OPTION_SKIP, 1),
	{
		{ MGC_ASSET_LOC_CALLBACK | MGC_ASSET_TYPE_TEXT, 1, NULL, 0 },
	},
	{
		MGC_OP_CALL, MGC_16B(9),			//  0
		MGC_OP_WAIT_EVENT, 0x21,			//  3
		MGC_OP_EVENT, 0x22,					//  5
		MGC_WAIT_4B(0),						//  7
		MGC_OP_END,							//  8
		MGC_OP_CALL, MGC_16B(15),			//  9
		MGC_OP_EVENT, 0x23,					// 12
		MGC_OP_RETURN,						// 14
		MGC_OP_EVENT, 0x24,					// 15
		MGC_WAIT_4B(1),						// 17
		MGC_OP_RETURN,						// 18
	}
};
MGC_DATA(g_CineError, 1, 4) =
{
	MGC_HEADER(0, 1), { { 0, 0, NULL, 0 } }, { MGC_OP_EVENT, 1, 0x7A, MGC_OP_END }
};

u8 Test_CineFlow()
{
	CHECK(1, CineStart(&g_CineFlow));
	CHECK(2, MGC_IsLooping() && MGC_IsSkipable());
	CineFrame(1);
	CHECK(3, g_LastEvent == 0x24);
	CineFrame(1);
	CHECK(4, g_LastEvent == 0x24);
	CineFrame(1); // Back from the two sub-routines, then the event
	CHECK(5, g_LastEvent == 0x21);
	CineFrame(3);
	CHECK(6, g_LastEvent == 0x21);
	g_Answer = TRUE;
	CineFrame(1);
	CHECK(7, g_LastEvent == 0x22);
	CineFrame(1);
	CHECK(8, g_LastEvent == MGC_EVENT_END && MGC_IsPlaying());
	CineFrame(1);
	CHECK(9, g_LastEvent == 0x24);
	MGC_Stop();
	CHECK(10, !MGC_IsPlaying());
	CHECK(11, CineStart(&g_CineError));
	CineFrame(1);
	CHECK(12, g_LastEvent == MGC_EVENT_ERROR && !MGC_IsPlaying());
	return 0;
}

const c8 g_Text[] = "AB\n\f\x05" "C";

const MGC_Header g_TaskHeader = MGC_HEADER(0, 5);
const MGC_Asset g_TaskAssets[] =
{
	{ MGC_ASSET_LOC_ABSOLUTE | MGC_ASSET_TYPE_SPRT_PAT, 1, g_Pattern, 8 },
	{ MGC_ASSET_LOC_CALLBACK | MGC_ASSET_TYPE_TEXT, 4, NULL, 0 },
	{ MGC_ASSET_LOC_ABSOLUTE | MGC_ASSET_TYPE_PALETTE, 2, g_Colors, MGC_ASSET_SIZE(2, 3) },
	{ MGC_ASSET_LOC_ABSOLUTE | MGC_ASSET_TYPE_FONT, 5, PRINT_DEFAULT_FONT, MGC_FONT_TILE },
	{ MGC_ASSET_LOC_ABSOLUTE | MGC_ASSET_TYPE_SPRT_PAT | MGC_ASSET_COMPRESS, 1, g_Packed, 0 },
};
const u8 g_TaskCommands[] =
{
	MGC_OP_SCR_MODE, VDP_MODE_SCREEN2,
	MGC_OP_SCR_CLEAR,
	MGC_OP_PRINT_LOAD, 3, 1,
	MGC_OP_SPRITE_LOAD, 0, 3,
	MGC_OP_SPRITE_SET, 0, 100, 50, 3, 15,
	MGC_OP_SPRITE_SET, 1, 10, 20, 4, 14,
	MGC_OP_SPRITE_MOVE, 8, 0, MGC_DELTA(-24), MGC_DELTA(8),
	MGC_OP_SPRITE_MOVE_GRP, 2, 4, 1, 16, 0,
	MGC_OP_WAIT_TASK, MGC_TASK_SPRITE_MOVE,
	MGC_OP_EVENT, 1,
	MGC_OP_PRINT_POS, 2, 3,
	MGC_OP_PRINT_TXT_SEQ, 1, 3,
	MGC_OP_WAIT_ALL_TASK,
	MGC_OP_EVENT, 2,
	MGC_OP_PAL_SET_PART, 2,
	MGC_OP_PAL_FADE_BLACK, 2,
	MGC_OP_WAIT_TASK, MGC_TASK_PALETTE_FADE,
	MGC_OP_EVENT, 3,
	MGC_OP_SPRITE_LOAD, 4, 32,
	MGC_WAIT_4B(15),
	MGC_OP_END
};

const void* GetText(u8 asset) { asset; return g_Text; }

u8 Test_CineTask()
{
	MGC_SetDataCallback(GetText);
	CHECK(1, CineStart(&g_CineFlow)); // The callbacks
	MGC_InitializeEx(&g_TaskHeader, g_TaskAssets, g_TaskCommands);
	CineFrame(1);
	CHECK(2, VDP_Peek(g_SpritePatternLow + 24 + 7, 0) == 8);
	CHECK(3, VDP_GetSpritePositionX(0) == 100 && MGC_GetPendingTaskNumber() == 3);
	CineFrame(4);
	CHECK(4, VDP_GetSpritePositionX(0) == 100 - 6 && VDP_GetSpritePositionX(1) == 10 + 4);
	CineFrame(3);
	CHECK(5, g_LastEvent == 0);
	CineFrame(1);
	CHECK(6, g_LastEvent == 1 && VDP_GetSpritePositionX(0) == 100 - 12);
	CHECK(7, VDP_GetSpritePositionY(0) == 50 + 4 && VDP_GetSpritePositionX(1) == 10 + 4);
	CineFrame(1); // A
	CHECK(8, VDP_Peek(g_ScreenLayoutLow + 3 * 32 + 2, 0) != 0 && VDP_Peek(g_ScreenLayoutLow + 3 * 32 + 3, 0) == 0);
	u8 a = VDP_Peek(g_ScreenLayoutLow + 3 * 32 + 2, 0);
	CineFrame(2);
	CHECK(9, VDP_Peek(g_ScreenLayoutLow + 3 * 32 + 3, 0) == 0);
	CineFrame(1); // B
	CHECK(10, VDP_Peek(g_ScreenLayoutLow + 3 * 32 + 3, 0) == a + 1);
	CineFrame(3 + 3 + 4); // New line, then a pause of 5 frames
	CHECK(11, IsVRAMFilled(g_ScreenLayoutLow + 4 * 32, 0, 32, 0));
	CineFrame(1); // C
	u8 x = 0;
	loop (i, 32)
		if (VDP_Peek(g_ScreenLayoutLow + 4 * 32 + i, 0) == a + 2)
			x++;
	CHECK(12, x == 1 && g_Seg == 4);
	CineFrame(3); // End of the text, and the palette
	CHECK(13, g_LastEvent == 2);
	CHECK(14, g_MGC_Palette[6] == 0x71 && g_MGC_Palette[7] == 6 && g_MGC_Palette[8] == 4);
	CineFrame(2);
	CHECK(15, g_MGC_Palette[6] == 0x60 && g_MGC_Palette[7] == 5 && g_MGC_Palette[8] == 3);
	CineFrame(11);
	CHECK(16, g_LastEvent == 2 && g_MGC_Palette[6] == 0x10);
	CineFrame(1);
	CHECK(17, g_LastEvent == 3 && g_MGC_Palette[6] == 0 && g_MGC_Palette[7] == 0);
	CHECK(18, IsVRAMFilled(g_SpritePatternLow + 32 * 8, 0, PACKED_SIZE, 0x5A));
	MGC_Stop();
	return 0;
}

const u8 g_CineVideo[] =
{
	HEADER(MGV_FREQ_60HZ | MGV_LOOP | 1),
	0x82, 1, 2, MGV_CMD_EVENT, 0x31, MGV_CMD_END_FRAME_PAL_N, 1, 1, 0, 0, MGV_CMD_END_SEGMENT
};

MGC_DATA(g_CineMovie, 2, 32) =
{
	MGC_HEADER(0, 2),
	{
		{ MGC_ASSET_LOC_ABSOLUTE | MGC_ASSET_TYPE_MUSIC, 9, g_Pattern, 16 },
		{ MGC_ASSET_LOC_CALLBACK | MGC_ASSET_TYPE_MOVIE, 5, NULL, 0 },
	},
	{
		MGC_OP_SFX_INIT, 0,
		MGC_OP_MUSIC_PLAY, 0,
		MGC_OP_SFX_PLAY, 2,
		MGC_OP_SFX_STOP, // Not in this player
		MGC_OP_AUDIO_FADE_IN, 1,
		MGC_OP_SCR_MODE, VDP_MODE_SCREEN5,
		MGC_OP_MOVIE_PLAY, 1,
		MGC_OP_WAIT_TASK, MGC_TASK_MOVIE_PLAY,
		MGC_OP_EVENT, 7,
		MGC_OP_MUSIC_STOP,
		MGC_WAIT_4B(3),
		MGC_OP_END
	}
};

const void* GetMovie(u8 asset) { asset; return g_Buffer; }

u8 Test_CineMovie()
{
	Mem_Copy(g_CineVideo, g_Buffer, sizeof(g_CineVideo));
	MGC_SetDataCallback(GetMovie);
	CHECK(1, CineStart(&g_CineMovie));
	CHECK(2, CineFrame(1));
	CHECK(3, g_LogLen == 3 && g_Log[0] == 0x93 && g_Log[1] == 0x91 && g_Log[2] == 0x9A);
	CHECK(4, g_MusicData == g_Pattern && g_Update == 9 && g_VolumeSet == 0);
	CHECK(5, MGV_IsPlaying() && !MGV_IsLooping());
	CHECK(6, CineFrame(1));
	CHECK(7, g_LastEvent == 0x31 && g_Seg == 5);
	CHECK(8, g_MGV_Pointer == g_Buffer + 8 + 10 && g_VolumeSet == 1);
	// The next segment has other data at the same address
	g_Buffer[0] = 0x81;
	g_Buffer[1] = 0x99;
	g_Buffer[2] = MGV_CMD_END_FRAME;
	g_Buffer[3] = MGV_CMD_END_VIDEO;
	CHECK(9, CineFrame(1));
	CHECK(10, g_Seg == 6 && MGV_IsPlaying());
	CHECK(11, IsVRAMFilled(0x0000, 0, 1, 0x99));
	CHECK(12, CineFrame(1));
	CHECK(13, !MGV_IsPlaying() && g_LastEvent == 7);
	CHECK(14, g_LogLen == 4 && g_Log[3] == 0x92);
	g_Update = 0;
	CineFrame(1);
	CHECK(15, g_Update == 0);
	MGC_Stop();
	return 0;
}

//-----------------------------------------------------------------------------
// Program entry point
const Test g_Tests[] =
{
	{ "MGV header",  Test_VideoHeader },
	{ "MGV command", Test_VideoCommands },
	{ "MGV event",   Test_VideoEvents },
	{ "MGC tile",    Test_CineTile },
	{ "MGC flow",    Test_CineFlow },
	{ "MGC task",    Test_CineTask },
	{ "MGC movie",   Test_CineMovie },
};

void main()
{
	RunTests("MSXgl movie tests", g_Tests, numberof(g_Tests));
}
