// ____________________________ 
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │  ▄▄▄   ▄▄▄  ▄▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██▄▀ ▀█▄  ██  
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ██   ▄▄█▀ ▀█▄█
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// PSG handler module
//
// References:
//  - AY-3-8910 Programmable Sound Generator Data Manual
//     http://map.grauw.nl/resources/sound/generalinstrument_ay-3-8910.pdf
//  - YM2149 Programmable Software-Controlled Sound Generator Manual
//     http://map.grauw.nl/resources/sound/yamaha_ym2149.pdf
//  - The Revised MSX Red Book - PSG
//     https://www.angelfire.com/art2/unicorndreams/msx/RR-PSG.html
//─────────────────────────────────────────────────────────────────────────────
#pragma once

//=============================================================================
// INCLUDES
//=============================================================================

#include "core.h"
#include "system_port.h"
#include "psg_reg.h"
#include "audio/audio.h"

//-----------------------------------------------------------------------------
// CHECK OPTIONS
//-----------------------------------------------------------------------------

// PSG_USE_DETECTION
#ifndef PSG_USE_DETECTION
	#warning PSG_USE_DETECTION is not defined in "msxgl_config.h"! Default value will be used: FALSE
	#define PSG_USE_DETECTION		FALSE
#endif

// PSG_USE_CHANNEL
#ifndef PSG_USE_CHANNEL
	#warning PSG_USE_CHANNEL is not defined in "msxgl_config.h"! Default value will be used: FALSE
	#define PSG_USE_CHANNEL			FALSE
#endif

#if ((PSG_CHIP) & PSG_DARKY)
	#include "device/darky.h"
#endif
#if ((PSG_CHIP) & PSG_OPNA)
	#include "audio/opna_reg.h"
#endif

//=============================================================================
// DEFINES
//=============================================================================

#define PSG_REG(a)				((a) & 0x0F)
#define PSG_CHAN(a)				((a) & 0x03)

// Number of PSG of each chip, and index of the first one
#define PSG_INTERNAL_NUM		(((PSG_CHIP) & PSG_INTERNAL) ? 1 : 0)
#define PSG_EXTERNAL_NUM		(((PSG_CHIP) & PSG_EXTERNAL) ? 1 : 0)
#define PSG_DARKY_NUM			(((PSG_CHIP) & PSG_DARKY) ? 2 : 0)
#define PSG_OPNA_NUM			(((PSG_CHIP) & PSG_OPNA) ? 1 : 0)
#define PSG_INTERNAL_IDX		0
#define PSG_EXTERNAL_IDX		(PSG_INTERNAL_IDX + PSG_INTERNAL_NUM)
#define PSG_DARKY_IDX			(PSG_EXTERNAL_IDX + PSG_EXTERNAL_NUM)
#define PSG_OPNA_IDX			(PSG_DARKY_IDX + PSG_DARKY_NUM)

// Number of PSG (1 to 5)
#define PSG_DEVICE_NUM			(PSG_OPNA_IDX + PSG_OPNA_NUM)
#if (PSG_DEVICE_NUM == 0)
	#error PSG_CHIP must have at least one chip!
#endif

// Register and channel of a given PSG (0 to PSG_DEVICE_NUM-1), for the functions with a `reg` or `chan` parameter
#define PSG_DEVICE_REG(dev, a)	(((dev) << 4) | PSG_REG(a))
#define PSG_DEVICE_CHAN(dev, a)	(((dev) << 4) | PSG_CHAN(a))

// Ports of the first PSG
#if ((PSG_CHIP) & PSG_INTERNAL)
	#define PSG_PORT_REG		P_PSG_REGS     //< Used to select a specific register by writing its number (0 to 15)
	#define PSG_PORT_WRITE		P_PSG_DATA     //< Used to write to any register once it has been selected by the Address Port.	
	#define PSG_PORT_READ		P_PSG_STAT     //< Used to read any register once it has been selected by the Address Port.
	
#elif ((PSG_CHIP) & PSG_EXTERNAL)
	#define PSG_PORT_REG		P_PSG_EXT_REGS
	#define PSG_PORT_WRITE		P_PSG_EXT_DATA
	#define PSG_PORT_READ		P_PSG_EXT_STAT

#elif ((PSG_CHIP) & PSG_DARKY)
	#define PSG_PORT_REG		P_DARKY_PSG1_IDX
	#define PSG_PORT_WRITE		P_DARKY_PSG1_DATA
	#define PSG_PORT_READ		P_DARKY_PSG1_READ

#else // PSG_OPNA
	#define PSG_PORT_REG		P_OPNA_ADDR0
	#define PSG_PORT_WRITE		P_OPNA_DATA0
	#define PSG_PORT_READ		P_OPNA_DATA0
#endif

#if (PSG_DEVICE_NUM > 1)
	// Second PSG
	#define PSG2_REG(a)			PSG_DEVICE_REG(1, a)
	#define PSG2_CHAN(a)		PSG_DEVICE_CHAN(1, a)
#endif

// Channels
#define PSG_CHANNEL_A			0
#define PSG_CHANNEL_B			1
#define PSG_CHANNEL_C			2

// Mixer
#define PSG_TONE_A_ON			0b00000001
#define PSG_TONE_B_ON			0b00000010
#define PSG_TONE_C_ON			0b00000100
#define PSG_NOISE_A_ON			0b00001000
#define PSG_NOISE_B_ON			0b00010000
#define PSG_NOISE_C_ON			0b00100000
#define PSG_TONE_A_OFF			0
#define PSG_TONE_B_OFF			0
#define PSG_TONE_C_OFF			0
#define PSG_NOISE_A_OFF			0
#define PSG_NOISE_B_OFF			0
#define PSG_NOISE_C_OFF			0

#define PSG_USE_ENVELOPE		PSG_F_ENV

#if (PSG_USE_NOTES)

enum NOTE
{
	// Latin notation
	NOTE_DO = 0, // Do
	NOTE_DOd,    // Do#
	NOTE_RE,     // Re
	NOTE_REd,    // Re#
	NOTE_MI,     // Mi
	NOTE_FA,     // Fa
	NOTE_FAd,    // Fa#
	NOTE_SOL,    // Sol
	NOTE_SOLd,   // Sol#
	NOTE_LA,     // La
	NOTE_LAd,    // La#
	NOTE_SI,     // Si
	// Anglo-Germanic notation
	NOTE_C = 0,  // C 
	NOTE_Cd,     // C#
	NOTE_D,      // D
	NOTE_Dd,     // D#
	NOTE_E,      // E
	NOTE_F,      // F
	NOTE_Fd,     // F#
	NOTE_G,      // G
	NOTE_Gd,     // G#
	NOTE_A,      // A
	NOTE_Ad,     // A#
	NOTE_B       // B
};

// Tone period of each note, from the first octave to the eighth
extern const u16 g_PSG_Notes[];

#endif // (PSG_USE_NOTES)

//-----------------------------------------------------------------------------
typedef struct PSG_Data
{
	u16		Tone[3];	// 6
	u8		Noise;		// 1
	u8		Mixer;		// 1
	u8		Volume[3];	// 3
	u16		Envelope;	// 2
	u8		Shape;		// 1
	u8		IOPortA;	// 1
	u8		IOPortB;	// 1
} PSG_Data;

// Registers buffer of each PSG
#if (PSG_ACCESS == PSG_INDIRECT)
extern PSG_Data g_PSG_Regs;
#if (PSG_DEVICE_NUM > 1)
extern PSG_Data g_PSG2_Regs;
#endif
#if (PSG_DEVICE_NUM > 2)
extern PSG_Data g_PSG3_Regs;
#endif
#if (PSG_DEVICE_NUM > 3)
extern PSG_Data g_PSG4_Regs;
#endif
#if (PSG_DEVICE_NUM > 4)
extern PSG_Data g_PSG5_Regs;
#endif
#endif

//=============================================================================
// FUNCTIONS
//=============================================================================

// Group: Core

// Function: PSG_Initialize
// Initialize the PSG chips
// Must be called before any other function when PSG_CHIP has PSG_DARKY (enable the ports of the cartridge)
// or PSG_OPNA (set the clock of its PSG part)
#if ((PSG_CHIP) & (PSG_DARKY + PSG_OPNA))
void PSG_Initialize();
#else
inline void PSG_Initialize() {}
#endif

// Function: PSG_GetDeviceNum
// Get the number of PSG handled by the module (see PSG_CHIP)
//
// Return:
//   Number of PSG (1 to 5)
inline u8 PSG_GetDeviceNum() { return PSG_DEVICE_NUM; }

#if (PSG_USE_DETECTION)
// Function: PSG_DetectDevice
// Check if a given PSG is present. The internal PSG is always present
// This function requires PSG_USE_DETECTION compile option to be set to TRUE.
// Interruptions are enabled on exit
//
// Parameters:
//   dev - Index of the PSG (0 to PSG_DEVICE_NUM-1; or PSG_INTERNAL_IDX, PSG_EXTERNAL_IDX, PSG_DARKY_IDX, PSG_OPNA_IDX)
//
// Return:
//   FALSE if the PSG doesn't answer
bool PSG_DetectDevice(u8 dev);

// Function: PSG_GetPresentChips
// Get the chips of PSG_CHIP that are present
// This function requires PSG_USE_DETECTION compile option to be set to TRUE.
//
// Return:
//   Combination of PSG_INTERNAL, PSG_EXTERNAL, PSG_DARKY and PSG_OPNA
u8 PSG_GetPresentChips();
#endif

// Group: Register

// Function: PSG_SetRegister
// Set the value of a given register
//
// Parameters:
//   reg   - Register to set. With several PSG, use PSG_DEVICE_REG(dev, reg)
//   value - Value to set
void PSG_SetRegister(u8 reg, u8 value);

// Function: PSG_GetRegister
// Get the value of a given register
//
// Parameters:
//   reg - Register to get. With several PSG, use PSG_DEVICE_REG(dev, reg)
//
// Return:
//   Value of the register
u8 PSG_GetRegister(u8 reg);

// Group: Helper
// With several PSG, the channel can be from any of them: use PSG_DEVICE_CHAN(dev, chan).
// The functions without channel are for the first PSG: use PSG_SetRegister for the other ones.
#if (PSG_USE_EXTRA)
// Function: PSG_SetTone
// Set the tone period of a given channel (tone generator control register)
//
// Parameters:
//   chan   - Channel to set (0 to 2; or PSG_CHANNEL_A, PSG_CHANNEL_B, PSG_CHANNEL_C)
//   period - Period to set (12-bits value)
void PSG_SetTone(u8 chan, u16 period);

// Function: PSG_SetNoise
// Set the noise period (noise generator control register)
//
// Parameters:
//   period - Period to set (5-bits value)
void PSG_SetNoise(u8 period);

// Function: PSG_SetMixer
// Setup mixer by enabling tune and noise generators for each channel (mixer control enable register)
//
// Parameters:
//   mix - Mixer value to set
void PSG_SetMixer(u8 mix);

// Function: PSG_SetVolume
// Set the volume of a given channel (Amplitude control register)
//
// Parameters:
//   chan - Channel to set (0 to 2; or PSG_CHANNEL_A, PSG_CHANNEL_B, PSG_CHANNEL_C)
//   vol  - Volume to set (4-bits value)
void PSG_SetVolume(u8 chan, u8 vol);

// Function: PSG_SetEnvelope
// Set the envelope period (Envelope priod control register)
//
// Parameters:
//   period - Period to set (16-bits value)
void PSG_SetEnvelope(u16 period);

// Function: PSG_SetShape
// Set the envelope shape (Envelope shape control register)
//
// Parameters:
//   shape - Shape to set (4-bits value)
void PSG_SetShape(u8 shape);

// Function: PSG_EnableTone
// Enable/disable tone on the given channel
//
// Parameters:
//   chan - Channel to set (0 to 2; or PSG_CHANNEL_A, PSG_CHANNEL_B, PSG_CHANNEL_C)
//   val  - TRUE to enable, FALSE to disable
void PSG_EnableTone(u8 chan, bool val);

// Function: PSG_EnableNoise
// Enable/disable noise on the given channel
//
// Parameters:
//   chan - Channel to set (0 to 2; or PSG_CHANNEL_A, PSG_CHANNEL_B, PSG_CHANNEL_C)
//   val  - TRUE to enable, FALSE to disable
void PSG_EnableNoise(u8 chan, bool val);

// Function: PSG_EnableEnvelope
// Enable/disable envelope on the given channel
//
// Parameters:
//   chan - Channel to set (0 to 2; or PSG_CHANNEL_A, PSG_CHANNEL_B, PSG_CHANNEL_C)

void PSG_EnableEnvelope(u8 chan, bool val);

// Function: PSG_GetTone
// Get the tone period of the given channel
//
// Parameters:
//   chan - Channel to read (0 to 2; or PSG_CHANNEL_A, PSG_CHANNEL_B, PSG_CHANNEL_C)
//
// Return:
//   Tone period (12-bits value)
inline u16 PSG_GetTone(u8 chan)
{
	u8 reg = chan + (chan & 0x0F); // With several PSG, the PSG is in the bits #4 to #7
	u8 low = PSG_GetRegister(reg);
	return ((u16)(PSG_GetRegister(reg + 1) & 0x0F) << 8) | low;
}

// Function: PSG_GetNoise
// Get the noise period
//
// Return:
//   Noise period (5-bits value)
inline u8 PSG_GetNoise() { return PSG_GetRegister(PSG_REG_NOISE) & 0x1F; }

// Function: PSG_GetMixer
// Get the mixer value, in the format of <PSG_SetMixer>
//
// Return:
//   Mixer value (a bit is 1 when its tone or noise is enabled)
inline u8 PSG_GetMixer() { return ~PSG_GetRegister(PSG_REG_MIXER) & 0x3F; }

// Function: PSG_GetVolume
// Get the volume of the given channel
//
// Parameters:
//   chan - Channel to read (0 to 2; or PSG_CHANNEL_A, PSG_CHANNEL_B, PSG_CHANNEL_C)
//
// Return:
//   Volume (4-bits value), plus PSG_F_ENV when the channel uses the envelope
inline u8 PSG_GetVolume(u8 chan) { return PSG_GetRegister(PSG_REG_AMP_A + chan) & 0x1F; }

// Function: PSG_GetEnvelope
// Get the envelope period
//
// Return:
//   Envelope period (16-bits value)
inline u16 PSG_GetEnvelope()
{
	u8 low = PSG_GetRegister(PSG_REG_ENV);
	return ((u16)PSG_GetRegister(PSG_REG_ENV + 1) << 8) | low;
}

// Function: PSG_GetShape
// Get the envelope shape
//
// Return:
//   Envelope shape (4-bits value)
inline u8 PSG_GetShape() { return PSG_GetRegister(PSG_REG_SHAPE) & 0x0F; }

#if (PSG_USE_NOTES)
// Function: PSG_SetNote
// Set the tone of a given channel from a note
// This function requires PSG_USE_NOTES and PSG_USE_EXTRA compile options to be set to TRUE.
//
// Parameters:
//   chan   - Channel to set (0 to 2; or PSG_CHANNEL_A, PSG_CHANNEL_B, PSG_CHANNEL_C)
//   note   - Note to play (0 to 11; NOTE_DO to NOTE_SI, or NOTE_C to NOTE_B)
//   octave - Octave to play (0 to 7). The A at 440 Hz is NOTE_A in octave 3
inline void PSG_SetNote(u8 chan, u8 note, u8 octave) { PSG_SetTone(chan, g_PSG_Notes[(octave * 12) + note]); }
#endif // (PSG_USE_NOTES)

#endif //(PSG_USE_EXTRA)

// Function: PSG_Mute
// Silent all the PSG (set according registers)
void PSG_Mute();

#if (PSG_USE_RESUME)
// Function: PSG_Resume
// Resume the sound of all the PSG
void PSG_Resume();
#endif

#if (PSG_ACCESS == PSG_INDIRECT)

// Group: Indirect

// Function: PSG_Apply
// Send data to registers #0 to #13 of all the PSG
void PSG_Apply();

#endif

#if (PSG_USE_CHANNEL)

// Group: Channel info
// These functions require PSG_USE_CHANNEL compile option to be set to TRUE.

// Function: PSG_GetChannelCount
// Get the number of channels of all the PSG (3 for each)
//
// Return:
//   Number of channels
inline u8 PSG_GetChannelCount() { return PSG_DEVICE_NUM * 3; }

// Function: PSG_GetChannelVolume
// Get the current volume of a given channel
//
// Parameters:
//   chan - Channel index (0 to 2 for the first PSG, 3 to 5 for the second, etc.)
//
// Return:
//   Volume from 0 (off) to 15 (max). Always 15 when the channel uses the envelope
u8 PSG_GetChannelVolume(u8 chan);

// Function: PSG_GetChannelType
// Get the type of a given channel
//
// Parameters:
//   chan - Channel index
//
// Return:
//   Channel type (always CHANNEL_TYPE_TONE)
inline u8 PSG_GetChannelType(u8 chan) { chan; return CHANNEL_TYPE_TONE; }

#endif // (PSG_USE_CHANNEL)
