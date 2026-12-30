// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │  ▄▄  ▄▄  ▄▄▄  ▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██▀▄██ ██ ▄ ██ ▀
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ██ ▀██ ▀█▄█ ▀█▄▀
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// Cinematics: a list of commands with tiles, sprites, text, palettes, music and
// videos. The format is described in mgc.txt.
//
// The module does not depend on the ROM mapper, nor on a music player: the
// program gives it the functions for them (MGC_SetSegmentCallback, MGC_SetAudio).
//─────────────────────────────────────────────────────────────────────────────
#pragma once

//=============================================================================
// INCLUDES
//=============================================================================
#include "msxgl.h"

//=============================================================================
// DEFINES
//=============================================================================

// MGC file version [major:4|minor:4]
#define MGC_VERSION					0x10

// MGC header option flags
#define MGC_OPTION_SEG				0x80 // Segment size (0=8 KB, 1=16 KB)
#define MGC_OPTION_SEG_8K			0x00
#define MGC_OPTION_SEG_16K			0x80
#define MGC_OPTION_FREQ				0x40 // Target frequency (0=60 Hz, 1=50 Hz)
#define MGC_OPTION_FREQ_60HZ		0x00
#define MGC_OPTION_FREQ_50HZ		0x40
#define MGC_OPTION_SKIP				0x20 // Skip is allowed (0=no, 1=yes)
#define MGC_OPTION_LOOP				0x10 // Looping cinematic (0=no, 1=yes)
#define MGC_OPTION_VDP_MASK			0x07 // Target VDP
#define MGC_OPTION_VDP_TMS9918		0x00
#define MGC_OPTION_VDP_V9938		0x01
#define MGC_OPTION_VDP_V9958		0x02
#define MGC_OPTION_VDP_V9968		0x03
#define MGC_OPTION_VDP_V9990		0x04

// MGC header structure
typedef struct MGC_Header
{
	c8		  Signature[3];	// "MGC"
	u8		  Version;		// MGC_VERSION
	u8		  Option;		// MGC_OPTION_*
	u8		  AssetNumber;	// Number of MGC_Asset after the header
} MGC_Header;

// MGC asset localisation flags
#define MGC_ASSET_LOC_MASK			0xC0 // Asset location mask
#define MGC_ASSET_LOC_EMBEDDED		0x00 // Embedded in the MGC file: the address is from the start of its header
#define MGC_ASSET_LOC_ABSOLUTE		0x40 // Absolute address
#define MGC_ASSET_LOC_VRAM			0x80 // VRAM address (not supported)
#define MGC_ASSET_LOC_CALLBACK		0xC0 // The callback of MGC_SetDataCallback gives the address
// MGC asset compression flag (format of the MGC_COMPRESS option)
#define MGC_ASSET_COMPRESS			0x20
// MGC asset type flags
#define MGC_ASSET_TYPE_MASK			0x0F
#define MGC_ASSET_TYPE_TILE_PAT		0x00 // Tiles pattern
#define MGC_ASSET_TYPE_TILE_COL		0x01 // Tiles color
#define MGC_ASSET_TYPE_TILE_LAY		0x02 // Tiles layout: the size is MGC_ASSET_SIZE(width, height)
#define MGC_ASSET_TYPE_SPRT_PAT		0x03 // Sprite pattern
#define MGC_ASSET_TYPE_BMP			0x04 // Bitmap
#define MGC_ASSET_TYPE_PALETTE		0x05 // Palette: for a partial one, the size is MGC_ASSET_SIZE(number, first color)
#define MGC_ASSET_TYPE_MUSIC		0x08 // Music
#define MGC_ASSET_TYPE_SFX			0x09 // SFX
#define MGC_ASSET_TYPE_MOVIE		0x0A // Movie
#define MGC_ASSET_TYPE_TEXT			0x0C // Plain text
#define MGC_ASSET_TYPE_LOC			0x0D // Localized text
#define MGC_ASSET_TYPE_FONT			0x0E // Font: the size is a MGC_FONT_* value

// Font types
#define MGC_FONT_TILE				0
#define MGC_FONT_BITMAP				1
#define MGC_FONT_VRAM				2

// Size of an asset with two values
#define MGC_ASSET_SIZE(low, high)	(((u16)(high) << 8) | (u8)(low))

// MGC asset structure
typedef struct MGC_Asset
{
	u8        Flags;		// MGC_ASSET_*
	u8        Segment;		// Segment of the data (not used by an embedded asset)
	const u8* Address;
	u16       Size;
} MGC_Asset;

#define MGC_TASK_INVALID			0xFF

// Tasks: they last several frames while the next commands are run
enum MGC_TASK
{
	MGC_TASK_SPRITE_MOVE, // Move sprite
	MGC_TASK_PRINT_SEQ, // Print a string character per character
	MGC_TASK_MOVIE_PLAY, // Play a movie
	MGC_TASK_PALETTE_FADE, // Fade the palette
	MGC_TASK_AUDIO_FADE, // Fade the sound
};

// MGC_TASK_SPRITE_MOVE data structure
typedef struct MGC_TaskData_SpriteMove
{
	u8        Sprite;
	u16       X; // Fixed-point 12:4
	u16       Y;
	i8        DX;
	i8        DY;
} MGC_TaskData_SpriteMove;

// MGC_TASK_PRINT_SEQ data structure
typedef struct MGC_TaskData_PrintSeq
{
	const c8* Text;
	u8        Asset; // MGC_ASSET_NONE for a localized text
	u8        Wait;
} MGC_TaskData_PrintSeq;

#define MGC_ASSET_NONE				0xFF

// MGC_TASK_PALETTE_FADE and MGC_TASK_AUDIO_FADE data structure
typedef struct MGC_TaskData_Fade
{
	u8        Wait;  // Frames of a step
	u8        Count; // Steps to do
	bool      Up;    // To white, or to the full volume
} MGC_TaskData_Fade;

// MGC task structure
typedef struct MGC_Task
{
	u8        Id;
	u8        Timer; // Frames before the end of the task or its next step; 0: free
	union
	{
		MGC_TaskData_SpriteMove SpriteMove;
		MGC_TaskData_PrintSeq   PrintSeq;
		MGC_TaskData_Fade       Fade;
	};
} MGC_Task;

// MGC system events, given to the event callback. The ones of the cinematic are 0x00 to 0x7F
enum MGC_EVENT
{
	MGC_EVENT_SYSTEM = 0x80,
	MGC_EVENT_ERROR = 0xFE, // Stopped at an unknown command
	MGC_EVENT_END = 0xFF, // End of the cinematic (also when it loops)
};

// 	MGC opcodes
// SCREEN
#define MGC_OP_SCR_DISABLE			0x00 // -					Disable screen display
#define MGC_OP_SCR_ENABLE			0x01 // -					Enable screen display
#define MGC_OP_SCR_MODE				0x02 // mm					Set screen mode (VDP_MODE_*)
#define MGC_OP_SCR_CLEAR			0x03 // -					Clear screen (VRAM set to 0)
#define MGC_OP_SCR_COLOR			0x04 // cc					Set screen color

// TILES
#define MGC_OP_TILE_PATTERN			0x10 // aa ii				Load tile pattern from asset aa to Pattern Table at index ii
#define MGC_OP_TILE_PAT_BANK		0x11 // aa ii bb			Load tile pattern from asset aa to Pattern Table at index ii in banks bb
#define MGC_OP_TILE_COLOR			0x12 // aa ii				Load tile color from asset aa to Color Table at index ii
#define MGC_OP_TILE_COLOR_BANK		0x13 // aa ii bb			Load tile color from asset aa to Color Table at index ii in banks bb
#define MGC_OP_TILE_DRAW			0x14 // aa xx yy			Draw tile layout from asset aa at position (xx, yy)
#define MGC_OP_TILE_SET				0x15 // xx yy ii			Put tile ii at position (xx, yy)
#define MGC_OP_TILE_FILL			0x16 // xx yy ww hh ii		Fill tile ii from position (xx, yy) of size (ww, hh)
#define MGC_OP_TILE_CLEAR			0x17 // ii					Fill the whole layout table with the given tile index

// SPRITES
#define MGC_OP_SPRITE_FLAG			0x20 // ff					Set sprite flags
#define MGC_OP_SPRITE_DISABLE		0x21 // -					Disable sprites
#define MGC_OP_SPRITE_ENABLE		0x22 // -					Enable sprites
#define MGC_OP_SPRITE_LOAD			0x23 // aa pp				Load sprite pattern from asset aa to Sprite Pattern Table at index pp
#define MGC_OP_SPRITE_SET			0x24 // ii xx yy pp cc		Set sprite SM1
#define MGC_OP_SPRITE_SET2			0x25 // ii xx yy pp cc		Set sprite SM2 [MSX2/2+/TR]
#define MGC_OP_SPRITE_POS			0x26 // ii xx yy			Set sprite position
#define MGC_OP_SPRITE_PAT			0x27 // ii pp				Set sprite pattern
#define MGC_OP_SPRITE_COL			0x28 // ii cc				Set sprite color (SM1)
#define MGC_OP_SPRITE_HIDE			0x29 // ii					Hide sprite
#define MGC_OP_SPRITE_HIDE_ALL		0x2A // ii					Hide all sprites from the given index
#define MGC_OP_SPRITE_MOVE			0x2E // tt ii xx yy			Move sprite ii for tt frames; xx yy: signed 1/16 pixels per frame
#define MGC_OP_SPRITE_MOVE_GRP		0x2F // nn tt ii xx yy		The same for the nn sprites from ii

// PRINT
#define MGC_OP_PRINT_LOAD			0x30 // aa ii				Load a font (Size of asset: MGC_FONT_*); ii: first tile, or line in the page 1 for MGC_FONT_VRAM
#define MGC_OP_PRINT_COLOR			0x31 // cc					Set text color [fg:4|bg:4]
#define MGC_OP_PRINT_FRAME			0x32 // xx yy ww hh			Set text frame (disabled if ww == 0) (PRINT_USE_FRAME)
#define MGC_OP_PRINT_CLEAR			0x33 // nn					Clear the text frame (PRINT_USE_FRAME)
#define MGC_OP_PRINT_POS			0x34 // xx yy				Set text cursor position
#define MGC_OP_PRINT_TEXT			0x35 // aa					Print text at the current cursor position
#define MGC_OP_PRINT_LOC			0x36 // ii					Print localized text at the current cursor position
#define MGC_OP_PRINT_TXT_SEQ		0x3E // aa tt				Print text character per character, each tt frames ('\f' and a byte n: a pause of n frames)
#define MGC_OP_PRINT_LOC_SEQ		0x3F // ii tt				Print localized text character per character

// PALETTE [MSX2/2+/TR]
#define MGC_OP_PAL_SET_FULL			0x50 // aa					Set a full palette (15 or 16 colors according to VDP_USE_PALETTE16)
#define MGC_OP_PAL_SET_PART			0x51 // aa					Set a partial palette (Size of asset: MGC_ASSET_SIZE(number, first color))
#define MGC_OP_PAL_FADE_BLACK		0x5E // tt					Fade the palette set by these commands to black: 7 steps of tt frames
#define MGC_OP_PAL_FADE_WHITE		0x5F // tt					Fade it to white

// AUDIO (functions of MGC_SetAudio)
#define MGC_OP_MUSIC_PLAY			0x80 // aa					Play the given music
#define MGC_OP_MUSIC_STOP			0x81 // -					Stop current music
#define MGC_OP_SFX_INIT				0x84 // aa					Initialize SFX bank
#define MGC_OP_SFX_PLAY				0x85 // ii					Play the given SFX
#define MGC_OP_SFX_STOP				0x86 // -					Stop current SFX
#define MGC_OP_AUDIO_FADE_IN		0x8E // tt					Fade in sound: 15 steps of tt frames
#define MGC_OP_AUDIO_FADE_OUT		0x8F // tt					Fade out sound

// MOVIE [MSX2/2+/TR]
#define MGC_OP_MOVIE_PLAY			0xA0 // aa					Play the given movie, once
#define MGC_OP_MOVIE_STOP			0xA1 // -					Stop current movie

// WAIT (4-bit)
#define MGC_OP_WAIT4				0xE0 // -					Wait n+1 frames (1~16)

// SYSTEM
#define MGC_OP_WAIT8				0xF0 // nn					Wait nn+1 frames (1~256)
#define MGC_OP_WAIT16				0xF1 // nnnn				Wait nnnn+1 frames (1~65536)
#define MGC_OP_WAIT_TASK			0xF2 // nn					Wait for completion of a given tasks id
#define MGC_OP_WAIT_ALL_TASK		0xF3 // -					Wait for all tasks completion
#define MGC_OP_WAIT_EVENT			0xF4 // ee					Wait until the event callback returns TRUE for this event
#define MGC_OP_EVENT				0xF8 // ee					Trigger an event
#define MGC_OP_CALL					0xF9 // aaaa				Call a sub-routine; aaaa: from the first command
#define MGC_OP_RETURN				0xFB // -					Return from a sub-routine
#define MGC_OP_END					0xFF // -					End of cinematic

// MGC file structure in C: number of assets, and of bytes of the commands (at least; the others are 0).
// Tables without a size are simpler: see MGC_InitializeEx
#define MGC_DATA(name, num, size)	const struct { MGC_Header Header; MGC_Asset Assets[num]; u8 Data[size]; } name
// Header of a cinematic
#define MGC_HEADER(option, num)		{ { 'M', 'G', 'C' }, MGC_VERSION, (option), (num) }

// Commands with 16-bit or signed values
#define MGC_WAIT_4B(x)				(MGC_OP_WAIT4 + ((x) & 0x0F))
#define MGC_16B(x)					((x) & 0xFF), ((u16)(x) >> 8)
#define MGC_DELTA(x)				((u8)(i8)(x))

// Functions prototype
typedef bool (*MGC_EventCB)(u8 event); // Trigger or wait for an event (only MGC_OP_WAIT_EVENT uses the value returned)
typedef const void* (*MGC_DataCB)(u8 asset); // Request an asset address
typedef u16 (*MGC_SegmentCB)(u16 segment); // Set the segment seen in the bank of the data, and return the previous one

// Functions of a music player; NULL for the ones that it does not have.
// They are called with the segment of the music in the bank of the data.
typedef struct MGC_Audio
{
	void (*PlayMusic)(const void* data);
	void (*StopMusic)();
	void (*Update)();					// Called each frame, by the interruption handler
	void (*InitSFX)(const void* data);	// The effects are in the segment of the music
	void (*PlaySFX)(u8 index);
	void (*StopSFX)();
	void (*SetVolume)(u8 volume);		// For the fades: 0 to 15
} MGC_Audio;

//=============================================================================
// VARIABLES
//=============================================================================

extern u16 g_MGC_Wait;
extern const MGC_Header* g_MGC_Header;
extern const MGC_Asset* g_MGC_Assets;
extern const u8* g_MGC_Pointer;
extern MGC_EventCB g_MGC_EventCB;
extern MGC_DataCB g_MGC_DataCB;
extern MGC_SegmentCB g_MGC_SegmentCB;
extern MGC_Task g_MGC_Task[MGC_TASK_MAX];
#if (MGC_USE_AUDIO)
extern const MGC_Audio* g_MGC_Audio;
#endif
#if ((MGC_USE_PALETTE) && (MSX_VERSION >= MSX_2))
extern u8 g_MGC_Palette[32]; // Palette set by the cinematic, for the fades
#endif

//=============================================================================
// FUNCTIONS
//=============================================================================

// Group: Core

// Function: MGC_Initialize
// Initialize cinematic for playback
//
// Parameters:
//   data - Address of the cinematic. It must be always visible: not in the bank of the segments of its assets
//
// Return:
//   FALSE if the signature is wrong
bool MGC_Initialize(const void* data);

// Function: MGC_InitializeEx
// Initialize a cinematic whose parts are in different tables. The addresses of its embedded assets
// are from the header.
//
// Parameters:
//   header   - Header (see MGC_HEADER)
//   assets   - Table of the assets
//   commands - First command
void MGC_InitializeEx(const MGC_Header* header, const MGC_Asset* assets, const u8* commands);

// Function: MGC_SetEventCallback
// Set the function called for the events of the cinematic
inline void MGC_SetEventCallback(MGC_EventCB cb) { g_MGC_EventCB = cb; }

// Function: MGC_SetDataCallback
// Set the function that gives the address of the MGC_ASSET_LOC_CALLBACK assets
inline void MGC_SetDataCallback(MGC_DataCB cb) { g_MGC_DataCB = cb; }

// Function: MGC_SetSegmentCallback
// Set the function that changes the segment of the data (NULL: the data are not in segments).
// It is also called by the interruption handler. The cinematic changes this bank: a program that
// uses it too must set its segment again after <MGC_Update>.
//
// Parameters:
//   cb - Function that sets the segment of the bank, and returns the previous one
inline void MGC_SetSegmentCallback(MGC_SegmentCB cb) { g_MGC_SegmentCB = cb; }

#if (MGC_USE_AUDIO)
// Function: MGC_SetAudio
// Set the functions of the music player (NULL: no sound). To be called before <MGC_Initialize>.
inline void MGC_SetAudio(const MGC_Audio* audio) { g_MGC_Audio = audio; }
#endif

// Function: MGC_IsPlaying
// Tell if a cinematic is playing
inline bool MGC_IsPlaying() { return g_MGC_Pointer != NULL; }

// Function: MGC_IsLooping
// Is the cinematic looping
inline bool MGC_IsLooping() { return (g_MGC_Header->Option & MGC_OPTION_LOOP) != 0; }

// Function: MGC_IsSkipable
// Is the cinematic skipable (the program reads the key and calls <MGC_Stop>)
inline bool MGC_IsSkipable() { return (g_MGC_Header->Option & MGC_OPTION_SKIP) != 0; }

// Function: MGC_Stop
// Stop the cinematic with its tasks, its movie and its music
void MGC_Stop();

// Function: MGC_Update
// Update a cinematic frame. To be called once per frame.
void MGC_Update();

// Function: MGC_InterruptHandler
// Handle v-blank interruption: the music and the movie. To be called in the interruption handler.
void MGC_InterruptHandler();

// Function: MGC_HasPendingTask
// Check if a given type of task is pending
bool MGC_HasPendingTask(u8 id);

// Function: MGC_GetPendingTaskNumber
// Get the number of pending tasks
u8 MGC_GetPendingTaskNumber();

// Group: Asset

// Function: MGC_GetAssetFlag
// Get asset flag
inline u8 MGC_GetAssetFlag(u8 asset) { return g_MGC_Assets[asset].Flags; }

// Function: MGC_IsAssetCompressed
// Is asset compressed?
inline bool MGC_IsAssetCompressed(u8 asset) { return (g_MGC_Assets[asset].Flags & MGC_ASSET_COMPRESS) != 0; }

// Function: MGC_GetAssetSegment
// Get asset segment
inline u8 MGC_GetAssetSegment(u8 asset) { return g_MGC_Assets[asset].Segment; }

// Function: MGC_GetAssetAddress
// Get asset address according to its localisation flag
const void* MGC_GetAssetAddress(u8 asset);

// Function: MGC_GetAssetSize
// Get asset size
inline u16 MGC_GetAssetSize(u8 asset) { return g_MGC_Assets[asset].Size; }
