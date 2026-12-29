// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │  ▄▄ ▄  ▄▄▄  ▄ ▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██ █ ██   ██▀█
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▀█▀  ▀█▄█ ██ █
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// VGM replayer
//  https://vgmrips.net/wiki/VGM_Specification
//─────────────────────────────────────────────────────────────────────────────
#pragma once

#include "psg.h"
#include "scc.h"

//-----------------------------------------------------------------------------
// CHECK OPTIONS
//-----------------------------------------------------------------------------

// VGM_USE_OPL4
#ifndef VGM_USE_OPL4
	#warning VGM_USE_OPL4 is not defined in "msxgl_config.h"! Default value will be used: FALSE
	#define VGM_USE_OPL4	FALSE
#endif

// VGM_USE_OPNA
#ifndef VGM_USE_OPNA
	#warning VGM_USE_OPNA is not defined in "msxgl_config.h"! Default value will be used: FALSE
	#define VGM_USE_OPNA	FALSE
#endif

//=============================================================================
// DEFINES
//=============================================================================

// VGM playback state flag
enum VGM_STATE
{
	VGM_STATE_50HZ = 0b00000001,
	VGM_STATE_LOOP = 0b00000010,
	VGM_STATE_OPL2 = 0b00001000, // OPL2 song played on the OPL4 (register values need to be adapted)
	VGM_STATE_STOP = 0b01000000, // Stopped: resume starts from a clean state
	VGM_STATE_PLAY = 0b10000000,
};

// VGM chips flag (same values than LVGM_CHIP)
enum VGM_CHIP
{
	VGM_CHIP_PSG      = 0b00000001, // AY-3-8910
	VGM_CHIP_MSXMUSIC = 0b00000010, // YM2413/OPLL
	VGM_CHIP_MSXAUDIO = 0b00000100, // Y8950/OPL1
	VGM_CHIP_SCC      = 0b00001000, // K051649
	VGM_CHIP_SCCI     = 0b00010000, // K052539
	VGM_CHIP_PSG2     = 0b00100000, // 2nd AY-3-8910
	VGM_CHIP_OPL4     = 0b01000000, // YMF278B (also OPL2/OPL3 data)
	VGM_CHIP_OPNA     = 0b10000000, // YM2608 (also YM2203 data)

	VGM_CHIP_AY8910    = VGM_CHIP_PSG,
	VGM_CHIP_YM2149    = VGM_CHIP_PSG,
	VGM_CHIP_K051649   = VGM_CHIP_SCC,
	VGM_CHIP_YM2413    = VGM_CHIP_MSXMUSIC,
	VGM_CHIP_OPLL      = VGM_CHIP_MSXMUSIC,
	VGM_CHIP_Y8950     = VGM_CHIP_MSXAUDIO,
	VGM_CHIP_YM3526    = VGM_CHIP_MSXAUDIO,
	VGM_CHIP_OPL1      = VGM_CHIP_MSXAUDIO,
	VGM_CHIP_MOONSOUND = VGM_CHIP_OPL4,
	VGM_CHIP_YMF278B   = VGM_CHIP_OPL4,
	VGM_CHIP_YM2608    = VGM_CHIP_OPNA,
	VGM_CHIP_MAKOTO    = VGM_CHIP_OPNA,
};

#define VGM_WAIT_50HZ	882 // 50 Hz
#define VGM_WAIT_60HZ	735 // 60 Hz

// VGM header file data structure
typedef struct VGM_Header
{
	u32 Ident;			u32 EoF_offset;		u32 Version;		u32 SN76489_clock;
	u32 YM2413_clock;	u32 GD3_offset;		u32 Total_samples;	u32 Loop_offset;
	u32 Loop_samples;	u32 Rate;			u16 SN_FB;
											u8 SNW;
											u8 SF;				u32 YM2612_clock;
	u32 YM2151_clock;	u32 Data_offset;	u32 Sega_PCM_clock;	u32 SPCM_Interface;
	u32 RF5C68_clock;	u32 YM2203_clock;	u32 YM2608_clock;	u32 YM2610B_clock;
	u32 YM3812_clock;	u32 YM3526_clock;	u32 Y8950_clock;	u32 YMF262_clock;
	u32 YMF278B_clock;	u32 YMF271_clock;	u32 YMZ280B_clock;	u32 RF5C164_clock;
	u32 PWM_clock;		u32 AY8910_clock;	u8 AYT;
											u8 AY_Flags[3];		u8 VM;
																u8 dummy7D;
																u8 LB;
																u8 LM;
	u32 GB_DMG_clock;	u32 NES_APU_clock;	u32 MultiPCM_clock;	u32 uPD7759_clock;
	u32 OKIM6258_clock;	u8 OF;
						u8 KF;
						u8 CF;
						u8 dummy97;			u32 OKIM6295_clock;	u32 K051649_clock;
	u32 K054539_clock;	u32 HuC6280_clock;	u32 C140_clock;		u32 K053260_clock;
	u32 Pokey_clock;	u32 QSound_clock;	u32 SCSP_clock;		u32 Extra_Hdr_ofs;
	u32 WonderSwan_clock; u32 VSU_clock;	u32 SAA1099_clock;	u32 ES5503_clock;
	u32 ES5506_clock;	u16 ES_chns;
						u8 CD;
						u8 dummyD7;			u32 X1_010_clock;	u32 C352_clock;
	u32 GA20_clock;		u32 dummyE4;		u32 dummyE8;		u32 dummyEC;
	u32 dummyF0;		u32 dummyF4;		u32 dummyF8;		u32 dummyFC;
} VGM_Header;

// VGM commands
enum VGM_COMMAND
{
	VGM_CMD_YM2413    = 0x51, // aa dd    | MSX-Music
	VGM_CMD_YM2203    = 0x55, // aa dd    | OPN
	VGM_CMD_YM2608_0  = 0x56, // aa dd    | OPNA (Makoto), part 0
	VGM_CMD_YM2608_1  = 0x57, // aa dd    | OPNA (Makoto), part 1
	VGM_CMD_YM3812    = 0x5A, // aa dd    | OPL2
	VGM_CMD_Y8950     = 0x5C, // aa dd    | MSX-Audio
	VGM_CMD_YMF262_0  = 0x5E, // aa dd    | OPL3, part 0
	VGM_CMD_YMF262_1  = 0x5F, // aa dd    | OPL3, part 1
	VGM_CMD_WAIT_16B  = 0x61, // nn nn    | Wait n samples
	VGM_CMD_WAIT_60HZ = 0x62, //          | Wait 735 samples (60th of a second)
	VGM_CMD_WAIT_50HZ = 0x63, //          | Wait 882 samples (50th of a second)
	VGM_CMD_END       = 0x66, //          | End of sound data
	VGM_CMD_BLOCK     = 0x67, // 66 tt ss ss ss ss data[s] | Data block
	VGM_CMD_WAIT_4B   = 0x70, //          | Wait n+1 samples (0x7n)
	VGM_CMD_DAC_WAIT  = 0x80, //          | Write to the DAC of the YM2612, then wait n samples (0x8n)
	VGM_CMD_AY8910    = 0xA0, // aa dd    | PSG. Bit #7 of aa: second PSG
	VGM_CMD_YMF278    = 0xD0, // pp aa dd | OPL4 (Moonsound)
	VGM_CMD_SCC       = 0xD2, // pp aa dd | SCC and SCC+
};

// VGM block value
enum VGM_BLOCK
{
	VGM_BLOCK_YM2608  = 0x81,
	VGM_BLOCK_YMF278B = 0x87,
	VGM_BLOCK_Y8950   = 0x88,
};

// VGM ports value
enum VGM_PORT
{
	VGM_PORT_OPL4_PART0 = 0,
	VGM_PORT_OPL4_PART1,
	VGM_PORT_OPL4_WAVE,

	VGM_PORT_OPNA_PART0 = 0,
	VGM_PORT_OPNA_PART1,
};

// VGM work variables
extern const VGM_Header* g_VGM_Header;
extern const u8* g_VGM_Pointer;
extern const u8* g_VGM_Loop;
extern u16       g_VGM_WaitCount;
extern u16       g_VGM_WaitFrame;
extern u8        g_VGM_State;

//=============================================================================
// FUNCTIONS
//=============================================================================

// Function: VGM_Initialize
// Initialize all the sound chips that the replayer can use (see VGM_USE_*)
void VGM_Initialize();

// Function: VGM_Play
// Start music playback
//
// Parameters:
//   addr - Address of source data
//   loop - If set to TRUE, playback restart when end is reached 
//
// Return:
//    TRUE if initialization succeed
bool VGM_Play(const void* addr, bool loop);

// Function: VGM_Stop
// Stop music playback
void VGM_Stop();

// Function: VGM_SetFrequency50Hz
// Change frequency to 50 Hz
inline void VGM_SetFrequency50Hz() { g_VGM_State |= VGM_STATE_50HZ; g_VGM_WaitFrame = VGM_WAIT_50HZ; }

// Function: VGM_SetFrequency60Hz
// Change frequency to 60 Hz
inline void VGM_SetFrequency60Hz() { g_VGM_State &= ~VGM_STATE_50HZ; g_VGM_WaitFrame = VGM_WAIT_60HZ; }

// Function: VGM_IsPlaying
// Check if music playing
//
// Return:
//   TRUE if music is playing
inline bool VGM_IsPlaying() { return g_VGM_State & VGM_STATE_PLAY; }

// Function: VGM_Mute
// Mute all the sound chips. The playback state is not changed
void VGM_Mute();

// Function: VGM_Resume
// Resume music playback
void VGM_Resume();

// Function: VGM_Pause
// Pause music playback
void VGM_Pause();

// Function: VGM_Decode
// Decode a frame of music
void VGM_Decode();

// Function: VGM_ContainsPSG
// Check if initialized song contains PSG data
//
// Return:
//   FALSE if music dont contains PSG data
inline bool VGM_ContainsPSG() { return (g_VGM_Header->Version >= 0x0151) && g_VGM_Header->AY8910_clock; }

// Function: VGM_ContainsMSXMusic
// Check if initialized song contains MSX-Music data
//
// Return:
//   FALSE if music dont contains MSX-Music data
inline bool VGM_ContainsMSXMusic() { return g_VGM_Header->YM2413_clock; }

// Function: VGM_ContainsMSXAudio
// Check if initialized song contains MSX-Audio data
//
// Return:
//   FALSE if music dont contains MSX-Audio data
inline bool VGM_ContainsMSXAudio() { return (g_VGM_Header->Version >= 0x0151) && g_VGM_Header->Y8950_clock; }

// Function: VGM_ContainsSCC
// Check if initialized song contains SCC data
//
// Return:
//   FALSE if music dont contains SCC data
inline bool VGM_ContainsSCC() { return (g_VGM_Header->Version >= 0x0161) && g_VGM_Header->K051649_clock; }

// Function: VGM_ContainsSCCI
// Check if initialized song contains SCC+/K052539 data
//
// Return:
//   FALSE if music dont contains SCC+/K052539 data
inline bool VGM_ContainsSCCI() { return (g_VGM_Header->Version >= 0x0161) && g_VGM_Header->K051649_clock  && ((g_VGM_Header->K051649_clock & 0x80000000) != 0); }

// Function: VGM_ContainsOPL2
// Check if initialized song contains OPL2/YM3812 data
//
// Return:
//   FALSE if music dont contains OPL2/YM3812 data
inline bool VGM_ContainsOPL2() { return (g_VGM_Header->Version >= 0x0151) && g_VGM_Header->YM3812_clock; }

// Function: VGM_ContainsOPL3
// Check if initialized song contains OPL3/YMF262 data
//
// Return:
//   FALSE if music dont contains OPL3/YMF262 data
inline bool VGM_ContainsOPL3() { return (g_VGM_Header->Version >= 0x0151) && g_VGM_Header->YMF262_clock; }

// Function: VGM_ContainsOPL4
// Check if initialized song contains OPL4/YMF278B data
//
// Return:
//   FALSE if music dont contains OPL4/YMF278B data
inline bool VGM_ContainsOPL4() { return (g_VGM_Header->Version >= 0x0151) && g_VGM_Header->YMF278B_clock; }

// Function: VGM_ContainsOPN
// Check if initialized song contains OPN/YM2203 data
//
// Return:
//   FALSE if music dont contains OPN/YM2203 data
inline bool VGM_ContainsOPN() { return (g_VGM_Header->Version >= 0x0151) && g_VGM_Header->YM2203_clock; }

// Function: VGM_ContainsOPNA
// Check if initialized song contains OPNA/YM2608 data
//
// Return:
//   FALSE if music dont contains OPNA/YM2608 data
inline bool VGM_ContainsOPNA() { return (g_VGM_Header->Version >= 0x0151) && g_VGM_Header->YM2608_clock; }

// Function: VGM_GetFileChips
// Get chips list of a VGM data without playing it
//
// Parameters:
//   addr - Address of the VGM data
//
// Return:
//   Chip list (see <VGM_CHIP>)
inline u8 VGM_GetFileChips(const void* addr)
{
	const VGM_Header* head = (const VGM_Header*)addr;
	u8 chip = 0;
	if (head->YM2413_clock)
		chip |= VGM_CHIP_MSXMUSIC;
	if (head->Version >= 0x0151)
	{
		if (head->AY8910_clock)
			chip |= (head->AY8910_clock & 0x40000000) ? (VGM_CHIP_PSG | VGM_CHIP_PSG2) : VGM_CHIP_PSG; // Bit 30: dual chip
		if (head->Y8950_clock)
			chip |= VGM_CHIP_MSXAUDIO;
		if (head->YMF278B_clock || head->YM3812_clock || head->YMF262_clock)
			chip |= VGM_CHIP_OPL4;
		if (head->YM2608_clock || head->YM2203_clock)
			chip |= VGM_CHIP_OPNA;
	}
	if ((head->Version >= 0x0161) && head->K051649_clock)
		chip |= (head->K051649_clock & 0x80000000) ? VGM_CHIP_SCCI : VGM_CHIP_SCC; // Bit 31: K052539
	return chip;
}
