// ____________________________ 
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄ ▄  ▄▄▄ ▄▄ ▄     ▄▄         ▄▄ ▄  
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██▀█ ▀█▄  ▀█▄▀ ▄▄ ██▄█ ██ █  ▄██ ▄  ▄█▀▄
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ██ █ ▄▄█▀ ██ █    ██ █ ▀█▄█ ▀▄██ ██ ▀█▄▀
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// MSX-Audio (Y8950) handler module
//
// References:
//  - 
//─────────────────────────────────────────────────────────────────────────────

//=============================================================================
// INCLUDES
//=============================================================================

#include "msx-audio.h"
#include "system.h"
#include "system_port.h"
#include "memory.h"

//=============================================================================
// DEFINES
//=============================================================================

//=============================================================================
// READ-ONLY DATA
//=============================================================================
const c8 g_MSXAudio_Ident[] = "AUDIO";

//=============================================================================
// MEMORY DATA
//=============================================================================

#if (MSXAUDIO_USE_RESUME)
bool g_MSXAudio_DoBackup = TRUE;
u8 g_MSXAudio_RegBackup[16];
#define MSXAUDIO_DOBACKUP(do)	g_MSXAudio_DoBackup = do
#else
#define MSXAUDIO_DOBACKUP(do)
#endif

#if (MSXAUDIO_USE_CHANNEL)
u8 g_MSXAudio_ChanKey[9];   // Copy of the key registers (R#B0-B8)
u8 g_MSXAudio_ChanTrig[9];  // Their values since the last read, merged
u8 g_MSXAudio_ChanRhythm;   // Copy of the rhythm register (R#BD)
u8 g_MSXAudio_ChanRhyTrig;  // Its values since the last read, merged
#endif

//=============================================================================
// FUNCTIONS
//=============================================================================

//-----------------------------------------------------------------------------
// Initialize MSX-Audio module
void MSXAudio_Initialize()
{
	MSXAudio_Detect();
	#if (MSXAUDIO_USE_RESUME)
	Mem_Set(0, g_MSXAudio_RegBackup, 16);
	#endif
	#if (MSXAUDIO_USE_CHANNEL)
	Mem_Set(0, g_MSXAudio_ChanKey, 9);
	Mem_Set(0, g_MSXAudio_ChanTrig, 9);
	g_MSXAudio_ChanRhythm = 0;
	g_MSXAudio_ChanRhyTrig = 0;
	#endif
}

//-----------------------------------------------------------------------------
// Search for MSX-Audio (YM2413) chip
bool MSXAudio_Detect()
{
	return (Port_Read(P_MSXAUDIO_INDEX) | 0x06) == 0x06; // can be 0x00 for Moonsound
}

//-----------------------------------------------------------------------------
// Set MSX-Audio register value
void MSXAudio_SetRegister(u8 reg, u8 value)
{
	Port_Write(P_MSXAUDIO_INDEX, reg);
	Port_Write(P_MSXAUDIO_DATA, value);

	#if (MSXAUDIO_USE_RESUME)
	if (g_MSXAudio_DoBackup && ((reg & 0xF0)) == 0xB0) // MSXAUDIO_REG_CTRL_x
		g_MSXAudio_RegBackup[reg & 0x0F] = value;
	#endif

	#if (MSXAUDIO_USE_CHANNEL)
	u8 i = reg - MSXAUDIO_REG_CTRL_1;
	if (i < 9)
	{
		g_MSXAudio_ChanKey[i] = value;
		g_MSXAudio_ChanTrig[i] |= value;
	}
	else if (reg == MSXAUDIO_REG_RHYTHM)
	{
		g_MSXAudio_ChanRhythm = value;
		g_MSXAudio_ChanRhyTrig |= value;
	}
	#endif
}

//-----------------------------------------------------------------------------
// Get MSX-Audio register value (most of the registers are write-only)
u8 MSXAudio_GetRegister(u8 reg)
{
	Port_Write(P_MSXAUDIO_INDEX, reg);
	return Port_Read(P_MSXAUDIO_DATA);
}

//-----------------------------------------------------------------------------
// Mute MSX-Audio sound
void MSXAudio_Mute()
{
	MSXAUDIO_DOBACKUP(FALSE);
	loop (i, 9)
	{
		MSXAudio_SetRegister(MSXAUDIO_REG_CTRL_1 + i, 0); // seem to be enough
	}
	MSXAUDIO_DOBACKUP(TRUE);
}

#if (MSXAUDIO_USE_RESUME)
//-----------------------------------------------------------------------------
// Resume MSX-Audio sound
void MSXAudio_Resume()
{
	loop (i, 9)
	{
		MSXAudio_SetRegister(MSXAUDIO_REG_CTRL_1 + i, g_MSXAudio_RegBackup[i]); // seem to be enough
	}
}
#endif

#if (MSXAUDIO_USE_CHANNEL)
//-----------------------------------------------------------------------------
// Get the current volume of a given channel
u8 MSXAudio_GetChannelVolume(u8 chan)
{
	u8 on;
	if (chan < 9) // FM channel
	{
		if ((chan >= 6) && (g_MSXAudio_ChanRhythm & 0x20)) // Used by the rhythm instruments
			return 0;
		on = (g_MSXAudio_ChanKey[chan] | g_MSXAudio_ChanTrig[chan]) & 0x20; // Key on
		g_MSXAudio_ChanTrig[chan] = 0;
		return on ? 15 : 0;
	}
	chan -= 9;
	if (chan == 5) // ADPCM
		return (Port_Read(P_MSXAUDIO_INDEX) & MSXAUDIO_STATUS_PCM) ? 15 : 0;

	// Rhythm instrument
	if (!(g_MSXAudio_ChanRhythm & 0x20)) // Rhythm mode
		return 0;
	u8 bit = 0x10 >> chan; // BD, SD, TOM, TCY, HH
	on = (g_MSXAudio_ChanRhythm | g_MSXAudio_ChanRhyTrig) & bit;
	g_MSXAudio_ChanRhyTrig &= ~bit;
	return on ? 15 : 0;
}
#endif

#if (MSXAUDIO_USE_ADPCM)
#define MSXAUDIO_F_MASK_ALL		(MSXAUDIO_F_MASK_T1 | MSXAUDIO_F_MASK_T2 | MSXAUDIO_F_MASK_EOS | MSXAUDIO_F_MASK_BUF)

//-----------------------------------------------------------------------------
// Tell if the interruptions are enabled
static __NAKED bool MSXAudio_IsInterruptEnabled()
{
	__asm
		ld hl,1
		ld a,i	// P/V = IFF2
		ret pe
		ld a,i	// Wrong when an interruption came during the first read
		ret pe
		dec l
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Write ADPCM data into the sample RAM of the cartridge
void MSXAudio_ADPCMLoad(const u8* data, u16 addr, u16 size)
{
	// The buffer ready flag is needed to wait, but it also asks for an interruption that nobody handles:
	// the interruptions are disabled while it is set
	bool enabled = MSXAudio_IsInterruptEnabled();
	DisableInterrupt();
	MSXAudio_SetRegister(MSXAUDIO_REG_ADPCM_CTRL, MSXAUDIO_F_ADPCM_RESET);
	MSXAudio_SetRegister(MSXAUDIO_REG_ADPCM_CTRL, MSXAUDIO_F_ADPCM_REC | MSXAUDIO_F_ADPCM_MEM); // Write to the memory
	MSXAudio_SetRegister(MSXAUDIO_REG_MODE_CTRL, 0); // 256 Kbit DRAM: addresses in units of 4 bytes
	MSXAudio_SetRegister(MSXAUDIO_REG_START_L, (u8)addr);
	MSXAudio_SetRegister(MSXAUDIO_REG_START_H, (u8)(addr >> 8));
	addr += size - 1;
	MSXAudio_SetRegister(MSXAUDIO_REG_STOP_L, (u8)addr);
	MSXAudio_SetRegister(MSXAUDIO_REG_STOP_H, (u8)(addr >> 8));
	size <<= 2; // 16384 units give 0: 65536 bytes with the do-while
	do
	{
		DisableInterrupt();
		Port_Write(P_MSXAUDIO_INDEX, MSXAUDIO_REG_FLAG_CTRL);
		Port_Write(P_MSXAUDIO_DATA, MSXAUDIO_F_MASK_ALL & ~MSXAUDIO_F_MASK_BUF);
		Port_Write(P_MSXAUDIO_DATA, MSXAUDIO_F_IRQ_RESET);
		Port_Write(P_MSXAUDIO_INDEX, MSXAUDIO_REG_ADPCM_DATA);
		Port_Write(P_MSXAUDIO_DATA, *data++);
		while (!(Port_Read(P_MSXAUDIO_INDEX) & MSXAUDIO_STATUS_BUFFER)) {} // Data written? (0xFF without chip: no endless loop)
		Port_Write(P_MSXAUDIO_INDEX, MSXAUDIO_REG_FLAG_CTRL);
		Port_Write(P_MSXAUDIO_DATA, MSXAUDIO_F_MASK_ALL); // The flag can be set again right after a reset
		if (enabled)
			EnableInterrupt();
	} while (--size);
	DisableInterrupt();
	MSXAudio_SetRegister(MSXAUDIO_REG_ADPCM_CTRL, MSXAUDIO_F_ADPCM_RESET); // End of the memory access
	MSXAudio_SetRegister(MSXAUDIO_REG_ADPCM_CTRL, 0);
	MSXAudio_SetRegister(MSXAUDIO_REG_FLAG_CTRL, MSXAUDIO_F_IRQ_RESET);
	MSXAudio_SetRegister(MSXAUDIO_REG_FLAG_CTRL, MSXAUDIO_F_MASK_ALL); // No interruption at the end of a sample
	if (enabled)
		EnableInterrupt();
}
#endif
