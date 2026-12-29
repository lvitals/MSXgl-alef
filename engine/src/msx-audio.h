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
#pragma once

//=============================================================================
// INCLUDES
//=============================================================================

#include "core.h"
#include "msx-audio_reg.h"
#include "audio/audio.h"

//-----------------------------------------------------------------------------
// CHECK OPTIONS
//-----------------------------------------------------------------------------

// MSXAUDIO_USE_CHANNEL
#ifndef MSXAUDIO_USE_CHANNEL
	#warning MSXAUDIO_USE_CHANNEL is not defined in "msxgl_config.h"! Default value will be used: FALSE
	#define MSXAUDIO_USE_CHANNEL	FALSE
#endif

// MSXAUDIO_USE_ADPCM
#ifndef MSXAUDIO_USE_ADPCM
	#warning MSXAUDIO_USE_ADPCM is not defined in "msxgl_config.h"! Default value will be used: FALSE
	#define MSXAUDIO_USE_ADPCM	FALSE
#endif

//=============================================================================
// DEFINES
//=============================================================================

//=============================================================================
// PROTOTYPE
//=============================================================================

// Function: MSXAudio_Initialize
// Initialize MSX-Audio module
void MSXAudio_Initialize();

// Function: MSXAudio_Detect
// Search for MSX-Audio (Y8950) chip
//
// Return:
//   FALSE if no MSX-Audio chip found
bool MSXAudio_Detect();

// Function: MSXAudio_SetRegister
// Set MSX-Audio register value
//
// Parameters:
//   reg   - Register to set
//   value - Value to set
void MSXAudio_SetRegister(u8 reg, u8 value);

// Function: MSXAudio_GetRegister
// Get MSX-Audio register value
//
// Parameters:
//   reg - Register to get
//
// Return:
//   Value of the register
u8 MSXAudio_GetRegister(u8 reg);

// Function: MSXAudio_Mute
// Mute MSX-Audio sound
void MSXAudio_Mute();

#if (MSXAUDIO_USE_RESUME)
// Function: MSXAudio_Resume
// Resume MSX-Audio sound
void MSXAudio_Resume();
#endif

#if (MSXAUDIO_USE_CHANNEL)

// Group: Channel info
// These functions require MSXAUDIO_USE_CHANNEL compile option to be set to TRUE.

// Function: MSXAudio_GetChannelCount
// Get the number of channels (9 FM, 5 rhythm instruments, ADPCM)
//
// Return:
//   Number of channels
inline u8 MSXAudio_GetChannelCount() { return 15; }

// Function: MSXAudio_GetChannelVolume
// Get the current volume of a given channel (from the values written with <MSXAudio_SetRegister>)
//
// Parameters:
//   chan - Channel index (0 to 8 for the FM channels, 9 to 13 for the rhythm instruments: bass drum, snare drum, tom-tom, cymbal, hi-hat; 14 for the ADPCM)
//
// Return:
//   15 when the key is on or the sample is playing, or was on since the last call; 0 otherwise
//   The ADPCM channel follows the busy bit of the chip: it can stay on after the end of a sample, until MSXAUDIO_F_ADPCM_RESET
u8 MSXAudio_GetChannelVolume(u8 chan);

// Function: MSXAudio_GetChannelType
// Get the type of a given channel
//
// Parameters:
//   chan - Channel index
//
// Return:
//   Channel type (see <CHANNEL_TYPE>)
inline u8 MSXAudio_GetChannelType(u8 chan) { return (chan < 9) ? CHANNEL_TYPE_FM_INST : (chan < 14) ? CHANNEL_TYPE_FM_RHYTHM : CHANNEL_TYPE_SAMPLE; }

#endif // (MSXAUDIO_USE_CHANNEL)

#if (MSXAUDIO_USE_ADPCM)

// Group: ADPCM
// This function requires MSXAUDIO_USE_ADPCM compile option to be set to TRUE.

// Function: MSXAudio_ADPCMLoad
// Write ADPCM data into the sample RAM of the cartridge (32 KB, up to 256 KB)
// Addresses are in units of 4 bytes, like the ones of <OPNA_ADPCMLoad>.
// The playback of a sample is stopped, and nothing else can access the chip during the load (a player in the interruption, for example).
// All the flags of the chip are masked on exit: the end of a sample gives no interruption (see <MSXAUDIO_REG_FLAG_CTRL>).
//
// Parameters:
//   data - Pointer to the ADPCM data
//   addr - Address in the sample RAM (in units of 4 bytes)
//   size - Size of the data (in units of 4 bytes, up to 16384)
void MSXAudio_ADPCMLoad(const u8* data, u16 addr, u16 size);

#endif // (MSXAUDIO_USE_ADPCM)
