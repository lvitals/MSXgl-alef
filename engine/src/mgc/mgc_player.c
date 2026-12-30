// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │  ▄▄  ▄▄  ▄▄▄  ▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██▀▄██ ██ ▄ ██ ▀
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ██ ▀██ ▀█▄█ ▀█▄▀
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
#include "mgc_player.h"
#include "vdp.h"
#include "memory.h"

#define MGC_HAS_PALETTE				((MGC_USE_PALETTE) && (MSX_VERSION >= MSX_2))
#define MGC_HAS_MOVIE				((MGC_USE_MOVIE) && (MSX_VERSION >= MSX_2))

#if (MGC_USE_PRINT)
	#include "print.h"
	#include "localize.h"
#endif
#if (MGC_HAS_MOVIE)
	#include "mgv/mgv_player.h"
#endif
#if (MGC_COMPRESS == MGC_COMPRESS_PLETTER)
	#include "compress/pletter.h"
	#define MGC_UNPACK(name)		Pletter_##name
#elif (MGC_COMPRESS == MGC_COMPRESS_BITBUSTER)
	#include "compress/bitbuster.h"
	#define MGC_UNPACK(name)		Bitbuster_##name
#elif (MGC_COMPRESS == MGC_COMPRESS_ZX0)
	#include "compress/zx0.h"
	#define MGC_UNPACK(name)		ZX0_##name
#elif (MGC_COMPRESS != MGC_COMPRESS_NONE)
	#error MGC_COMPRESS: unknown format
#endif

//=============================================================================
// DEFINES
//=============================================================================

// Bit 16 of the address of a VRAM table
#if (VDP_VRAM_ADDR == VDP_VRAM_ADDR_17)
	#define MGC_HIGH(table)			g_##table##High
#else
	#define MGC_HIGH(table)			0
#endif

// Handler of a group of 16 opcodes. The program pointer is already on the next command.
// It returns FALSE to end the frame.
typedef bool (*MGC_OpFunc)(u8 op, const u8* arg);

#define ____						0xFF // Unknown opcode

// Group of opcodes: its handler and the size of the parameters of each one
typedef struct MGC_Group
{
	MGC_OpFunc Function;	// NULL: the commands of this group are ignored
	u8         Size[16];
} MGC_Group;

#define MGC_VOLUME_MAX				15
#define MGC_FADE_COLOR				7 // Steps of a palette fade

// Functions prototype
bool MGC_OpScreen(u8 op, const u8* arg);
bool MGC_OpWait(u8 op, const u8* arg);
bool MGC_OpSystem(u8 op, const u8* arg);
#if (MGC_USE_TILE)
	bool MGC_OpTile(u8 op, const u8* arg);
#else
	#define MGC_OpTile				NULL
#endif
#if (MGC_USE_SPRITE)
	bool MGC_OpSprite(u8 op, const u8* arg);
#else
	#define MGC_OpSprite			NULL
#endif
#if (MGC_USE_PRINT)
	bool MGC_OpPrint(u8 op, const u8* arg);
#else
	#define MGC_OpPrint				NULL
#endif
#if (MGC_HAS_PALETTE)
	bool MGC_OpPalette(u8 op, const u8* arg);
#else
	#define MGC_OpPalette			NULL
#endif
#if (MGC_USE_AUDIO)
	bool MGC_OpAudio(u8 op, const u8* arg);
#else
	#define MGC_OpAudio				NULL
#endif
#if (MGC_HAS_MOVIE)
	bool MGC_OpMovie(u8 op, const u8* arg);
#else
	#define MGC_OpMovie				NULL
#endif

//=============================================================================
// READ-ONLY DATA
//=============================================================================

const MGC_Group g_MGC_Groups[] =
{ //                     x0    x1    x2    x3    x4    x5    x6    x7    x8    x9    xA    xB    xC    xD    xE    xF
	{ MGC_OpScreen,  {    0,    0,    1,    0,    1, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____ } },
	{ MGC_OpTile,    {    2,    3,    2,    3,    3,    3,    5,    1, ____, ____, ____, ____, ____, ____, ____, ____ } },
	{ MGC_OpSprite,  {    1,    0,    0,    2,    5,    5,    3,    2,    2,    1,    1, ____, ____, ____,    4,    5 } },
	{ MGC_OpPrint,   {    2,    1,    4,    1,    2,    1,    1, ____, ____, ____, ____, ____, ____, ____,    2,    2 } },
	{ MGC_OpPalette, {    1,    1, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____,    1,    1 } },
	{ MGC_OpAudio,   {    1,    0, ____, ____,    1,    1,    0, ____, ____, ____, ____, ____, ____, ____,    1,    1 } },
	{ MGC_OpMovie,   {    1,    0, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____ } },
	{ MGC_OpWait,    {    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0 } },
	{ MGC_OpSystem,  {    1,    2,    1,    0,    1, ____, ____, ____,    1,    2, ____,    0, ____, ____, ____,    0 } },
};

// Group of an opcode, from its 4 high bits
const u8 g_MGC_GroupIndex[16] = { 0, 1, 2, 3, ____, 4, ____, ____, 5, ____, 6, ____, ____, ____, 7, 8 };

//=============================================================================
// VARIABLES
//=============================================================================

u16 g_MGC_Wait;							// Frames to wait
const MGC_Header* g_MGC_Header = NULL;
const MGC_Asset* g_MGC_Assets = NULL;
const u8* g_MGC_Pointer = NULL;			// Next command; NULL: no cinematic
const u8* g_MGC_Start;					// First command
const u8* g_MGC_Stack[MGC_CALL_MAX];	// Where the sub-routines return
u8 g_MGC_StackNum;
MGC_EventCB g_MGC_EventCB = NULL;
MGC_DataCB g_MGC_DataCB = NULL;
MGC_SegmentCB g_MGC_SegmentCB = NULL;
MGC_Task g_MGC_Task[MGC_TASK_MAX];

#if (MGC_USE_AUDIO)
const MGC_Audio* g_MGC_Audio = NULL;
volatile bool g_MGC_MusicOn = FALSE;
u8 g_MGC_MusicSeg;
u8 g_MGC_Volume;
#endif

#if (MGC_HAS_PALETTE)
u8 g_MGC_Palette[32];					// Current palette, for the fades
#endif

#if (MGC_HAS_MOVIE)
u8 g_MGC_MovieSeg;
const u8* g_MGC_MovieStart;				// Address of a segment of the movie
#endif

//=============================================================================
// HELPER FUNCTIONS
//=============================================================================

//-----------------------------------------------------------------------------
// Set the segment of the data
void MGC_SetSegment(u8 seg)
{
	if (g_MGC_SegmentCB)
		g_MGC_SegmentCB(seg);
}

//-----------------------------------------------------------------------------
// Get asset address according to its localisation flag
const void* MGC_GetAssetAddress(u8 asset)
{
	const u8* addr = g_MGC_Assets[asset].Address;
	u8 loc = g_MGC_Assets[asset].Flags & MGC_ASSET_LOC_MASK;
	if (loc == MGC_ASSET_LOC_EMBEDDED)
		return (const u8*)g_MGC_Header + (u16)addr;
	if (loc == MGC_ASSET_LOC_CALLBACK)
		return g_MGC_DataCB ? g_MGC_DataCB(asset) : NULL;
	return addr;
}

//-----------------------------------------------------------------------------
// Set the segment of an asset, and get its address
const void* MGC_OpenAsset(u8 asset)
{
	if ((g_MGC_Assets[asset].Flags & MGC_ASSET_LOC_MASK) != MGC_ASSET_LOC_EMBEDDED)
		MGC_SetSegment(g_MGC_Assets[asset].Segment);
	return MGC_GetAssetAddress(asset);
}

//-----------------------------------------------------------------------------
// Load an asset to the VRAM. The segment is already set
void MGC_LoadVRAM(u8 asset, const void* src, u16 destLow, u8 destHigh)
{
	destHigh; // Not used on MSX1
#if (MGC_COMPRESS != MGC_COMPRESS_NONE)
	if (MGC_IsAssetCompressed(asset))
	{
	#if (UNPACK_VRAM_128K)
		MGC_UNPACK(UnpackToVRAM_128K)(src, destLow, destHigh);
	#else
		MGC_UNPACK(UnpackToVRAM_16K)(src, destLow);
	#endif
		return;
	}
#endif
	VDP_WriteVRAM(src, destLow, destHigh, MGC_GetAssetSize(asset));
}

//-----------------------------------------------------------------------------
// Start a task (the first free one); NULL if there is none
MGC_Task* MGC_AddTask(u8 id, u8 timer)
{
	loop (i, MGC_TASK_MAX)
	{
		MGC_Task* task = &g_MGC_Task[i];
		if (task->Timer == 0)
		{
			task->Id = id;
			task->Timer = timer;
			return task;
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------
// End the tasks of a given type
void MGC_RemoveTask(u8 id)
{
	loop (i, MGC_TASK_MAX)
		if (g_MGC_Task[i].Id == id)
			g_MGC_Task[i].Timer = 0;
}

//-----------------------------------------------------------------------------
// Start a task that changes something in some steps; it replaces the one of the same type
void MGC_AddFade(u8 id, u8 wait, u8 count, bool up)
{
	if (wait == 0)
		wait = 1;
	MGC_RemoveTask(id);
	MGC_Task* task = MGC_AddTask(id, wait);
	if (task == NULL)
		return;
	task->Fade.Wait = wait;
	task->Fade.Count = count;
	task->Fade.Up = up;
}

//-----------------------------------------------------------------------------
// Check if a given type of task is pending
bool MGC_HasPendingTask(u8 id)
{
	loop (i, MGC_TASK_MAX)
		if ((g_MGC_Task[i].Timer > 0) && (g_MGC_Task[i].Id == id))
			return TRUE;
	return FALSE;
}

//-----------------------------------------------------------------------------
// Get the number of pending task
u8 MGC_GetPendingTaskNumber()
{
	u8 ret = 0;
	loop (i, MGC_TASK_MAX)
		if (g_MGC_Task[i].Timer > 0)
			ret++;
	return ret;
}

//-----------------------------------------------------------------------------
// Call the event callback
bool MGC_SendEvent(u8 event)
{
	return g_MGC_EventCB ? g_MGC_EventCB(event) : TRUE;
}

//=============================================================================
// SCREEN
//=============================================================================

//-----------------------------------------------------------------------------
// 0 - Screen operators handler
bool MGC_OpScreen(u8 op, const u8* arg)
{
	switch (op)
	{
	case MGC_OP_SCR_DISABLE:
		VDP_EnableDisplay(FALSE);
		break;

	case MGC_OP_SCR_ENABLE:
		VDP_EnableDisplay(TRUE);
		break;

	case MGC_OP_SCR_MODE:
		VDP_SetMode(arg[0]);
		break;

	case MGC_OP_SCR_CLEAR:
		VDP_ClearVRAM();
		break;

	case MGC_OP_SCR_COLOR:
		VDP_SetColor(arg[0]);
		break;
	}
	return TRUE;
}

#if (MGC_USE_TILE)
//=============================================================================
// TILE
//=============================================================================

//-----------------------------------------------------------------------------
// Load data to tile bank(s) in VRAM
void MGC_LoadTileBank(u8 asset, u16 destLow, u8 destHigh, u8 bank)
{
	const void* src = MGC_OpenAsset(asset);
	for (; bank & 0b111; bank >>= 1)
	{
		if (bank & 1)
			MGC_LoadVRAM(asset, src, destLow, destHigh);
		destLow += 0x0800;
	}
}

//-----------------------------------------------------------------------------
// VRAM address of a tile of the layout
u16 MGC_GetTileAddress(u8 x, u8 y)
{
	return g_ScreenLayoutLow + ((u16)y * 32) + x;
}

//-----------------------------------------------------------------------------
// 1 - Tile operators handler
bool MGC_OpTile(u8 op, const u8* arg)
{
	switch (op)
	{
	case MGC_OP_TILE_PATTERN:		// aa ii
	case MGC_OP_TILE_PAT_BANK:		// aa ii bb
		MGC_LoadTileBank(arg[0], g_ScreenPatternLow + ((u16)arg[1] * 8), MGC_HIGH(ScreenPattern), op == MGC_OP_TILE_PATTERN ? 1 : arg[2]);
		break;

	case MGC_OP_TILE_COLOR:			// aa ii
	case MGC_OP_TILE_COLOR_BANK:	// aa ii bb
		MGC_LoadTileBank(arg[0], g_ScreenColorLow + ((u16)arg[1] * 8), MGC_HIGH(ScreenColor), op == MGC_OP_TILE_COLOR ? 1 : arg[2]);
		break;

	case MGC_OP_TILE_DRAW:			// aa xx yy
	{
		u8 asset = arg[0];
		u8 w = (u8)MGC_GetAssetSize(asset);
		u8 h = (u8)(MGC_GetAssetSize(asset) >> 8);
		u16 dest = MGC_GetTileAddress(arg[1], arg[2]);
		const u8* src = MGC_OpenAsset(asset);
		if (MGC_IsAssetCompressed(asset)) // Whole lines only
		{
			MGC_LoadVRAM(asset, src, dest, MGC_HIGH(ScreenLayout));
			break;
		}
		loop (j, h)
		{
			VDP_WriteVRAM(src, dest, MGC_HIGH(ScreenLayout), w);
			src += w;
			dest += 32;
		}
		break;
	}

	case MGC_OP_TILE_SET:			// xx yy ii
		VDP_Poke(arg[2], MGC_GetTileAddress(arg[0], arg[1]), MGC_HIGH(ScreenLayout));
		break;

	case MGC_OP_TILE_FILL:			// xx yy ww hh ii
	{
		u16 dest = MGC_GetTileAddress(arg[0], arg[1]);
		loop (j, arg[3])
		{
			VDP_FillVRAM(arg[4], dest, MGC_HIGH(ScreenLayout), arg[2]);
			dest += 32;
		}
		break;
	}

	case MGC_OP_TILE_CLEAR:			// ii
		VDP_FillVRAM(arg[0], g_ScreenLayoutLow, MGC_HIGH(ScreenLayout), 32 * 24);
		break;
	}
	return TRUE;
}
#endif // (MGC_USE_TILE)

#if (MGC_USE_SPRITE)
//=============================================================================
// SPRITE
//=============================================================================

//-----------------------------------------------------------------------------
// Start the move of sprites
void MGC_MoveSprites(u8 num, const u8* arg) // tt ii xx yy
{
	if (arg[0] == 0)
		return;
	u8 sprt = arg[1];
	loop (i, num)
	{
		MGC_Task* task = MGC_AddTask(MGC_TASK_SPRITE_MOVE, arg[0]);
		if (task == NULL)
			return;
		task->SpriteMove.Sprite = sprt;
		task->SpriteMove.X = (u16)VDP_GetSpritePositionX(sprt) << 4;
		task->SpriteMove.Y = (u16)VDP_GetSpritePositionY(sprt) << 4;
		task->SpriteMove.DX = (i8)arg[2];
		task->SpriteMove.DY = (i8)arg[3];
		sprt++;
	}
}

//-----------------------------------------------------------------------------
// 2 - Sprite operators handler
bool MGC_OpSprite(u8 op, const u8* arg)
{
	switch (op)
	{
	case MGC_OP_SPRITE_FLAG:		// ff
		VDP_SetSpriteFlag(arg[0]);
		break;

	#if (MSX_VERSION >= MSX_2)
	case MGC_OP_SPRITE_DISABLE:
		VDP_EnableSprite(FALSE);
		break;

	case MGC_OP_SPRITE_ENABLE:
		VDP_EnableSprite(TRUE);
		break;

	case MGC_OP_SPRITE_SET2:		// ii xx yy pp cc
		VDP_SetSpriteExUniColor(arg[0], arg[1], arg[2], arg[3], arg[4]);
		break;
	#endif

	case MGC_OP_SPRITE_LOAD:		// aa pp
	{
		const void* src = MGC_OpenAsset(arg[0]);
		MGC_LoadVRAM(arg[0], src, g_SpritePatternLow + ((u16)arg[1] * 8), MGC_HIGH(SpritePattern));
		break;
	}

	case MGC_OP_SPRITE_SET:			// ii xx yy pp cc
		VDP_SetSpriteSM1(arg[0], arg[1], arg[2], arg[3], arg[4]);
		break;

	case MGC_OP_SPRITE_POS:			// ii xx yy
		VDP_SetSpritePosition(arg[0], arg[1], arg[2]);
		break;

	case MGC_OP_SPRITE_PAT:			// ii pp
		VDP_SetSpritePattern(arg[0], arg[1]);
		break;

	case MGC_OP_SPRITE_COL:			// ii cc
		VDP_SetSpriteColorSM1(arg[0], arg[1]);
		break;

	case MGC_OP_SPRITE_HIDE:		// ii
		VDP_HideSprite(arg[0]);
		break;

	case MGC_OP_SPRITE_HIDE_ALL:	// ii
		VDP_DisableSpritesFrom(arg[0]);
		break;

	case MGC_OP_SPRITE_MOVE:		// tt ii xx yy
		MGC_MoveSprites(1, arg);
		break;

	case MGC_OP_SPRITE_MOVE_GRP:	// nn tt ii xx yy
		MGC_MoveSprites(arg[0], arg + 1);
		break;
	}
	return TRUE;
}
#endif // (MGC_USE_SPRITE)

#if (MGC_USE_PRINT)
//=============================================================================
// PRINT
//=============================================================================

//-----------------------------------------------------------------------------
// Print the next character of a text. Returns the frames before the next one, 0 at the end
u8 MGC_PrintNext(MGC_TaskData_PrintSeq* seq)
{
	if (seq->Asset != MGC_ASSET_NONE)
		MGC_OpenAsset(seq->Asset);
	c8 chr = *seq->Text++;
	u8 wait = seq->Wait;
	switch (chr)
	{
	case 0:
		return 0;
	case '\n':
		Print_Return();
		break;
	case '\t':
		Print_Tab();
		break;
	case '\f':
		wait = *seq->Text++;
		break;
	#if (PRINT_SKIP_SPACE)
	case ' ':
		Print_Space();
		break;
	#endif
	default:
		Print_DrawChar(chr);
		break;
	}
	return wait ? wait : 1;
}

//-----------------------------------------------------------------------------
// Start to print a text character per character; it replaces the current one
void MGC_AddPrint(const c8* text, u8 asset, u8 wait)
{
	MGC_RemoveTask(MGC_TASK_PRINT_SEQ);
	MGC_Task* task = MGC_AddTask(MGC_TASK_PRINT_SEQ, 1);
	if (task == NULL)
		return;
	task->PrintSeq.Text = text;
	task->PrintSeq.Asset = asset;
	task->PrintSeq.Wait = wait;
}

//-----------------------------------------------------------------------------
// 3 - Print operators handler
bool MGC_OpPrint(u8 op, const u8* arg)
{
	switch (op)
	{
	case MGC_OP_PRINT_LOAD:			// aa ii
	{
		const void* font = MGC_OpenAsset(arg[0]);
		switch ((u8)MGC_GetAssetSize(arg[0]))
		{
		#if (PRINT_USE_TEXT)
		case MGC_FONT_TILE:
			Print_SetTextFont(font, arg[1]);
			break;
		#endif
		#if ((PRINT_USE_BITMAP) && (MSX_VERSION >= MSX_2))
		case MGC_FONT_BITMAP:
			Print_SetBitmapFont(font);
			break;
		#endif
		#if ((PRINT_USE_VRAM) && (MSX_VERSION >= MSX_2))
		case MGC_FONT_VRAM:
			Print_SetVRAMFont(font, 256 + arg[1], 0x0F, FALSE);
			break;
		#endif
		}
		break;
	}

	case MGC_OP_PRINT_COLOR:		// cc
		Print_SetColor(arg[0] >> 4, arg[0] & 0x0F);
		break;

	#if (PRINT_USE_FRAME)
	case MGC_OP_PRINT_FRAME:		// xx yy ww hh
		if (arg[2])
			Print_SetFrame(arg[0], arg[1], arg[2], arg[3]);
		else
			Print_DisableFrame();
		break;

	case MGC_OP_PRINT_CLEAR:		// nn
		Print_ClearFrame(arg[0]);
		break;
	#endif

	case MGC_OP_PRINT_POS:			// xx yy
		Print_SetPosition(arg[0], arg[1]);
		break;

	case MGC_OP_PRINT_TEXT:			// aa
		Print_DrawText(MGC_OpenAsset(arg[0]));
		break;

	case MGC_OP_PRINT_LOC:			// ii
		Print_DrawText(Loc_GetText(arg[0]));
		break;

	case MGC_OP_PRINT_TXT_SEQ:		// aa tt
		MGC_AddPrint(MGC_GetAssetAddress(arg[0]), arg[0], arg[1]);
		break;

	case MGC_OP_PRINT_LOC_SEQ:		// ii tt
		MGC_AddPrint(Loc_GetText(arg[0]), MGC_ASSET_NONE, arg[1]);
		break;
	}
	return TRUE;
}
#endif // (MGC_USE_PRINT)

#if (MGC_HAS_PALETTE)
//=============================================================================
// PALETTE
//=============================================================================

//-----------------------------------------------------------------------------
// Show the current palette
void MGC_ApplyPalette()
{
	VDP_SetPalette(g_MGC_Palette + (VDP_USE_PALETTE16 ? 0 : 2));
}

//-----------------------------------------------------------------------------
// Move a color component (0 to 7) one step to black or to white
u8 MGC_FadeComponent(u8 val, bool up)
{
	if (up)
		return val < 7 ? val + 1 : 7;
	return val ? val - 1 : 0;
}

//-----------------------------------------------------------------------------
// Do a step of a fade
void MGC_FadePalette(bool up)
{
	u8* pal = g_MGC_Palette;
	loop (i, 16)
	{
		u8 rb = pal[0];
		*pal++ = (u8)(MGC_FadeComponent((rb >> 4) & 7, up) << 4) | MGC_FadeComponent(rb & 7, up);
		*pal = MGC_FadeComponent(*pal & 7, up);
		pal++;
	}
	MGC_ApplyPalette();
}

//-----------------------------------------------------------------------------
// 5 - Palette operators handler
bool MGC_OpPalette(u8 op, const u8* arg)
{
	switch (op)
	{
	case MGC_OP_PAL_SET_FULL:		// aa
	case MGC_OP_PAL_SET_PART:		// aa
	{
		const u8* src = MGC_OpenAsset(arg[0]);
		u8 first = VDP_USE_PALETTE16 ? 0 : 1;
		u8 num = VDP_USE_PALETTE16 ? 16 : 15;
		if (op == MGC_OP_PAL_SET_PART)
		{
			num = (u8)MGC_GetAssetSize(arg[0]);
			first = (u8)(MGC_GetAssetSize(arg[0]) >> 8);
		}
		if (first + num > 16)
			break;
		MGC_RemoveTask(MGC_TASK_PALETTE_FADE);
		Mem_Copy(src, g_MGC_Palette + first * 2, num * 2);
		for (; num; --num)
		{
			VDP_SetPaletteEntry(first, *(const u16*)(g_MGC_Palette + first * 2));
			first++;
		}
		break;
	}

	case MGC_OP_PAL_FADE_BLACK:		// tt
	case MGC_OP_PAL_FADE_WHITE:		// tt
		MGC_AddFade(MGC_TASK_PALETTE_FADE, arg[0], MGC_FADE_COLOR, op == MGC_OP_PAL_FADE_WHITE);
		break;
	}
	return TRUE;
}
#endif // (MGC_HAS_PALETTE)

#if (MGC_USE_AUDIO)
//=============================================================================
// AUDIO
//=============================================================================

//-----------------------------------------------------------------------------
// Stop the music
void MGC_StopMusic()
{
	if (!g_MGC_MusicOn)
		return;
	g_MGC_MusicOn = FALSE; // No more update
	MGC_SetSegment(g_MGC_MusicSeg);
	if (g_MGC_Audio->StopMusic)
		g_MGC_Audio->StopMusic();
}

//-----------------------------------------------------------------------------
// Set the volume
void MGC_SetVolume(u8 volume)
{
	g_MGC_Volume = volume;
	if (g_MGC_Audio->SetVolume)
		g_MGC_Audio->SetVolume(volume);
}

//-----------------------------------------------------------------------------
// 8 - Audio operators handler
bool MGC_OpAudio(u8 op, const u8* arg)
{
	const MGC_Audio* audio = g_MGC_Audio;
	if (audio == NULL)
		return TRUE;

	switch (op)
	{
	case MGC_OP_MUSIC_PLAY:			// aa
		if (audio->PlayMusic == NULL)
			break;
		g_MGC_MusicOn = FALSE; // No update until the music is ready
		audio->PlayMusic(MGC_OpenAsset(arg[0]));
		g_MGC_MusicSeg = MGC_GetAssetSegment(arg[0]);
		g_MGC_MusicOn = TRUE;
		break;

	case MGC_OP_MUSIC_STOP:
		MGC_StopMusic();
		break;

	case MGC_OP_SFX_INIT:			// aa
		if (audio->InitSFX)
			audio->InitSFX(MGC_OpenAsset(arg[0]));
		break;

	case MGC_OP_SFX_PLAY:			// ii
		if (audio->PlaySFX)
		{
			MGC_SetSegment(g_MGC_MusicSeg);
			audio->PlaySFX(arg[0]);
		}
		break;

	case MGC_OP_SFX_STOP:
		if (audio->StopSFX)
			audio->StopSFX();
		break;

	case MGC_OP_AUDIO_FADE_IN:		// tt
	case MGC_OP_AUDIO_FADE_OUT:		// tt
	{
		bool in = (op == MGC_OP_AUDIO_FADE_IN);
		MGC_SetVolume(in ? 0 : MGC_VOLUME_MAX);
		MGC_AddFade(MGC_TASK_AUDIO_FADE, arg[0], MGC_VOLUME_MAX, in);
		break;
	}
	}
	return TRUE;
}
#endif // (MGC_USE_AUDIO)

#if (MGC_HAS_MOVIE)
//=============================================================================
// MOVIE
//=============================================================================

//-----------------------------------------------------------------------------
// Event callback of the movie: the next segment
void MGC_MovieEvent(u8 event)
{
	if (event == MGV_CMD_END_SEGMENT)
	{
		MGC_SetSegment(++g_MGC_MovieSeg);
		MGV_Jump(g_MGC_MovieStart);
	}
	else if (event < 0xF0)
		MGC_SendEvent(event & 0x7F);
}

//-----------------------------------------------------------------------------
// A - Movie operators handler
bool MGC_OpMovie(u8 op, const u8* arg)
{
	MGV_Stop();
	MGC_RemoveTask(MGC_TASK_MOVIE_PLAY);
	if (op == MGC_OP_MOVIE_PLAY)	// aa
	{
		g_MGC_MovieStart = MGC_OpenAsset(arg[0]);
		g_MGC_MovieSeg = MGC_GetAssetSegment(arg[0]);
		MGV_Initialize(MGC_MovieEvent);
		if (!MGV_Play(g_MGC_MovieStart))
			return TRUE;
		MGV_SetLoop(FALSE);
		if (MGC_AddTask(MGC_TASK_MOVIE_PLAY, 1) == NULL)
			MGV_Stop();
	}
	return TRUE;
}
#endif // (MGC_HAS_MOVIE)

//=============================================================================
// WAIT & SYSTEM
//=============================================================================

//-----------------------------------------------------------------------------
// E - Wait operators handler
bool MGC_OpWait(u8 op, const u8* arg)
{
	arg;
	g_MGC_Wait = op & 0x0F;
	return FALSE;
}

//-----------------------------------------------------------------------------
// F - System operators handler
bool MGC_OpSystem(u8 op, const u8* arg)
{
	switch (op)
	{
	case MGC_OP_WAIT8:				// nn
		g_MGC_Wait = arg[0];
		return FALSE;

	case MGC_OP_WAIT16:				// nnnn
		g_MGC_Wait = arg[0] | ((u16)arg[1] << 8);
		return FALSE;

	case MGC_OP_WAIT_TASK:			// nn
		if (!MGC_HasPendingTask(arg[0]))
			return TRUE;
		break;

	case MGC_OP_WAIT_ALL_TASK:
		if (MGC_GetPendingTaskNumber() == 0)
			return TRUE;
		break;

	case MGC_OP_WAIT_EVENT:			// ee
		if (MGC_SendEvent(arg[0]))
			return TRUE;
		if (g_MGC_Pointer == NULL) // Stopped by the callback
			return FALSE;
		break;

	case MGC_OP_EVENT:				// ee
		MGC_SendEvent(arg[0]);
		return TRUE;

	case MGC_OP_CALL:				// aaaa
		if (g_MGC_StackNum < MGC_CALL_MAX)
		{
			g_MGC_Stack[g_MGC_StackNum++] = g_MGC_Pointer;
			g_MGC_Pointer = g_MGC_Start + (arg[0] | ((u16)arg[1] << 8));
		}
		return TRUE;

	case MGC_OP_RETURN:
		if (g_MGC_StackNum)
			g_MGC_Pointer = g_MGC_Stack[--g_MGC_StackNum];
		return TRUE;

	case MGC_OP_END:
		if (MGC_IsLooping())
		{
			g_MGC_Pointer = g_MGC_Start;
			g_MGC_StackNum = 0;
		}
		else
			MGC_Stop();
		MGC_SendEvent(MGC_EVENT_END);
		return FALSE;
	}
	g_MGC_Pointer = arg - 1; // Do this command again at the next frame
	return FALSE;
}

//=============================================================================
// CORE
//=============================================================================

//-----------------------------------------------------------------------------
// Stop the cinematic
void MGC_Stop()
{
	g_MGC_Pointer = NULL;
	loop (i, MGC_TASK_MAX)
		g_MGC_Task[i].Timer = 0;
#if (MGC_HAS_MOVIE)
	MGV_Stop();
#endif
#if (MGC_USE_AUDIO)
	MGC_StopMusic();
#endif
}

//-----------------------------------------------------------------------------
// Initialize a cinematic whose parts are in different tables
void MGC_InitializeEx(const MGC_Header* header, const MGC_Asset* assets, const u8* commands)
{
	MGC_Stop();
	g_MGC_Header = header;
	g_MGC_Assets = assets;
	g_MGC_Start = commands;
	g_MGC_StackNum = 0;
	g_MGC_Wait = 0;
#if (MGC_USE_AUDIO)
	g_MGC_Volume = MGC_VOLUME_MAX;
#endif
	g_MGC_Pointer = commands;
}

//-----------------------------------------------------------------------------
// Initialize cinematic for playback
bool MGC_Initialize(const void* data)
{
	const MGC_Header* header = (const MGC_Header*)data;
	const MGC_Asset* assets = (const MGC_Asset*)(header + 1);
	if ((header->Signature[0] != 'M') || (header->Signature[1] != 'G') || (header->Signature[2] != 'C'))
	{
		MGC_Stop();
		return FALSE;
	}
	MGC_InitializeEx(header, assets, (const u8*)(assets + header->AssetNumber));
	return TRUE;
}

//-----------------------------------------------------------------------------
// Handle v-blank interruption
void MGC_InterruptHandler()
{
	u16 prev = 0;
	bool set = FALSE;

#if (MGC_USE_AUDIO)
	if (g_MGC_MusicOn && g_MGC_Audio->Update)
	{
		if (g_MGC_SegmentCB)
		{
			prev = g_MGC_SegmentCB(g_MGC_MusicSeg);
			set = TRUE;
		}
		g_MGC_Audio->Update();
	}
#endif

#if (MGC_HAS_MOVIE)
	if (MGV_IsPlaying())
	{
		if (g_MGC_SegmentCB) // The palette of a frame is read in the segment of the movie
		{
			u16 seg = g_MGC_SegmentCB(g_MGC_MovieSeg);
			if (!set)
				prev = seg;
			set = TRUE;
		}
		MGV_VBlankHandler();
	}
#endif

	if (set)
		g_MGC_SegmentCB(prev);
}

//-----------------------------------------------------------------------------
// Do a step of a fade task. Returns the frames before the next one, 0 at the end
u8 MGC_UpdateFade(MGC_Task* task)
{
	if (task->Timer)
		return task->Timer;

	#if (MGC_HAS_PALETTE)
	if (task->Id == MGC_TASK_PALETTE_FADE)
		MGC_FadePalette(task->Fade.Up);
	#endif
	#if (MGC_USE_AUDIO)
	if (task->Id == MGC_TASK_AUDIO_FADE)
		MGC_SetVolume(task->Fade.Up ? g_MGC_Volume + 1 : g_MGC_Volume - 1);
	#endif

	return --task->Fade.Count ? task->Fade.Wait : 0;
}

//-----------------------------------------------------------------------------
// Update pending tasks
void MGC_UpdateTask()
{
	loop (i, MGC_TASK_MAX)
	{
		MGC_Task* task = &g_MGC_Task[i];
		if (task->Timer == 0)
			continue;
		task->Timer--;

		switch (task->Id)
		{
		#if (MGC_USE_SPRITE)
		case MGC_TASK_SPRITE_MOVE:
			task->SpriteMove.X += task->SpriteMove.DX;
			task->SpriteMove.Y += task->SpriteMove.DY;
			VDP_SetSpritePosition(task->SpriteMove.Sprite, (u8)(task->SpriteMove.X >> 4), (u8)(task->SpriteMove.Y >> 4));
			break;
		#endif

		#if (MGC_USE_PRINT)
		case MGC_TASK_PRINT_SEQ:
			if (task->Timer == 0)
				task->Timer = MGC_PrintNext(&task->PrintSeq);
			break;
		#endif

		#if (MGC_HAS_MOVIE)
		case MGC_TASK_MOVIE_PLAY:
			MGC_SetSegment(g_MGC_MovieSeg);
			MGV_Decode();
			task->Timer = (MGV_IsPlaying() && g_MGC_Pointer) ? 1 : 0;
			break;
		#endif

		case MGC_TASK_PALETTE_FADE:
		case MGC_TASK_AUDIO_FADE:
			task->Timer = MGC_UpdateFade(task);
			break;
		}

		if (g_MGC_Pointer == NULL) // Stopped by the event callback of a movie
			return;
	}
}

//-----------------------------------------------------------------------------
// Update a cinematic frame
void MGC_Update()
{
	if (g_MGC_Pointer == NULL)
		return;

	MGC_UpdateTask();

	if (g_MGC_Wait > 0)
	{
		g_MGC_Wait--;
		return;
	}

	while (g_MGC_Pointer)
	{
		const u8* arg = g_MGC_Pointer;
		u8 op = *arg++;
		u8 index = g_MGC_GroupIndex[op >> 4];
		const MGC_Group* group = &g_MGC_Groups[index];
		if ((index == ____) || (group->Size[op & 0x0F] == ____))
		{
			MGC_Stop();
			MGC_SendEvent(MGC_EVENT_ERROR);
			return;
		}
		g_MGC_Pointer = arg + group->Size[op & 0x0F];
		if (group->Function && !group->Function(op, arg))
			return;
	}
}
