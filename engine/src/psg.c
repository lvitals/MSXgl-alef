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
#include "psg.h"
#include "system_port.h"
#include "system.h"
#include "asm.h"

//=============================================================================
// READ-ONLY DATA
//=============================================================================

#if (PSG_USE_NOTES)
const u16 g_PSG_Notes[] = {
//	C      C#     D      D#     E      F      F#     G      G#     A      A#     B
//	Do     Do#    Re     Re#    Mi     Fa     Fa#    Sol    Sol#   La     La#    Si        Octave
	0xD5D, 0xC9C, 0xBE7, 0xB3C, 0xA9B, 0xA02, 0x973, 0x8EB, 0x86B, 0x7F2, 0x780, 0x714, // 1
	0x6AF, 0x64E, 0x5F4, 0x59E, 0x54E, 0x501, 0x4BA, 0x476, 0x436, 0x3F9, 0x3C0, 0x38A, // 2
	0x357, 0x327, 0x2FA, 0x2CF, 0x2A7, 0x281, 0x25D, 0x23B, 0x21B, 0x1FD, 0x1E0, 0x1C5, // 3
	0x1AC, 0x194, 0x17D, 0x168, 0x153, 0x140, 0x12E, 0x11D, 0x10D, 0x0FE, 0x0F0, 0x0E3, // 4
	0x0D6, 0x0CA, 0x0BE, 0x0B4, 0x0AA, 0x0A0, 0x097, 0x08F, 0x087, 0x07F, 0x078, 0x071, // 5
	0x06B, 0x065, 0x05F, 0x05A, 0x055, 0x050, 0x04C, 0x047, 0x043, 0x040, 0x03C, 0x039, // 6
	0x035, 0x032, 0x030, 0x02D, 0x02A, 0x028, 0x026, 0x024, 0x022, 0x020, 0x01E, 0x01C, // 7
	0x01B, 0x019, 0x018, 0x016, 0x015, 0x014, 0x013, 0x012, 0x011, 0x010, 0x00F, 0x00E, // 8
};
#endif

//=============================================================================
// MEMORY DATA
//=============================================================================

#if (PSG_ACCESS == PSG_INDIRECT)
PSG_Data g_PSG_Regs;
#if (PSG_DEVICE_NUM > 1)
PSG_Data g_PSG2_Regs;
#endif
#if (PSG_DEVICE_NUM > 2)
PSG_Data g_PSG3_Regs;
#endif
#if (PSG_DEVICE_NUM > 3)
PSG_Data g_PSG4_Regs;
#endif
#if (PSG_DEVICE_NUM > 4)
PSG_Data g_PSG5_Regs;
#endif
#endif

#if (PSG_USE_RESUME)
u8 g_PSG_VolumeBackup[PSG_DEVICE_NUM * 3];
#endif

//=============================================================================
// SEVERAL PSG
//=============================================================================

#if ((PSG_DEVICE_NUM > 1) || (PSG_USE_DETECTION))

// Access to a port known at run time
#define PSG_PortWrite(port, value)	__asm__ volatile("out (c),a" : : "c"((u8)(port)), "a"((u8)(value)))
#define PSG_PortRead(port)			({ u8 __v; __asm__ volatile("in a,(c)" : "=a"(__v) : "c"((u8)(port))); __v; })

// Register port of each PSG. The data port is always the next one
static const u8 g_PSG_Ports[PSG_DEVICE_NUM] =
{
	#if ((PSG_CHIP) & PSG_INTERNAL)
	P_PSG_REGS,
	#endif
	#if ((PSG_CHIP) & PSG_EXTERNAL)
	P_PSG_EXT_REGS,
	#endif
	#if ((PSG_CHIP) & PSG_DARKY)
	P_DARKY_PSG1_IDX, P_DARKY_PSG2_IDX,
	#endif
	#if ((PSG_CHIP) & PSG_OPNA)
	P_OPNA_ADDR0,
	#endif
};

// Select a register and read it. The read port follows the data port, but the OPNA is read by its data port
static u8 PSG_ReadDevice(u8 dev, u8 reg)
{
	u8 port = g_PSG_Ports[dev];
	PSG_PortWrite(port, reg);
	#if ((PSG_CHIP) & PSG_OPNA)
	if (dev == PSG_OPNA_IDX)
		--port;
	#endif
	port += 2;
	return PSG_PortRead(port);
}

#endif

#if ((PSG_DEVICE_NUM > 1) && (PSG_ACCESS == PSG_INDIRECT))

// Registers buffer of each PSG
static u8* const g_PSG_Buffers[PSG_DEVICE_NUM] =
{
	(u8*)&g_PSG_Regs,
	(u8*)&g_PSG2_Regs,
	#if (PSG_DEVICE_NUM > 2)
	(u8*)&g_PSG3_Regs,
	#endif
	#if (PSG_DEVICE_NUM > 3)
	(u8*)&g_PSG4_Regs,
	#endif
	#if (PSG_DEVICE_NUM > 4)
	(u8*)&g_PSG5_Regs,
	#endif
};

#endif

//=============================================================================
// FUNCTIONS
//=============================================================================

#if ((PSG_CHIP) & (PSG_DARKY + PSG_OPNA))
//-----------------------------------------------------------------------------
// Initialize the PSG chips
void PSG_Initialize()
{
	#if ((PSG_CHIP) & PSG_DARKY)
	Port_Write(P_DARKY_ENABLE, DARKY_ID); // Enable the ports of the cartridge
	#endif
	#if ((PSG_CHIP) & PSG_OPNA)
	Port_Write(P_OPNA_ADDR0, OPNA_REG_PRESCALER_6); // Clock of the PSG part: 1/4 of the chip one (writing the address is enough)
	Port_Write(P_OPNA_DATA0, 0);
	#endif
}
#endif

//-----------------------------------------------------------------------------
// Set the value of a given register
void PSG_SetRegister(u8 reg, u8 value)
{
#if ((PSG_DEVICE_NUM > 1) && (PSG_ACCESS == PSG_INDIRECT))

	g_PSG_Buffers[reg >> 4][reg & 0x0F] = value;

#elif (PSG_DEVICE_NUM > 1)

	u8 port = g_PSG_Ports[reg >> 4];
	PSG_PortWrite(port, reg & 0x0F);
	PSG_PortWrite(++port, value);

#elif (PSG_ACCESS == PSG_INDIRECT)
	
	u8* ptr = (u8*)&g_PSG_Regs;
	ptr += reg;
	*ptr = value;

#else // if (PSG_ACCESS == PSG_DIRECT)

	Port_Write(PSG_PORT_REG, reg);
	Port_Write(PSG_PORT_WRITE, value);

#endif
}

//-----------------------------------------------------------------------------
// Get the value of a given register
u8 PSG_GetRegister(u8 reg)
{
#if ((PSG_DEVICE_NUM > 1) && (PSG_ACCESS == PSG_INDIRECT))

	return g_PSG_Buffers[reg >> 4][reg & 0x0F];

#elif (PSG_DEVICE_NUM > 1)

	return PSG_ReadDevice(reg >> 4, reg & 0x0F);

#elif (PSG_ACCESS == PSG_INDIRECT)

	u8* ptr = (u8*)&g_PSG_Regs;
	ptr += reg;
	return *ptr;

#else // if (PSG_ACCESS == PSG_DIRECT)

	Port_Write(PSG_PORT_REG, reg);
	return Port_Read(PSG_PORT_READ);

#endif
}

#if (PSG_USE_EXTRA)

//-----------------------------------------------------------------------------
// Set the tone period of a given channel (tone generator control register)
void PSG_SetTone(u8 chan, u16 period)
{
#if (PSG_DEVICE_NUM > 1)

	u8 reg = chan + (chan & 0x0F); // PSG in the bits #4 to #7
	PSG_SetRegister(reg, (u8)period);
	PSG_SetRegister(++reg, (u8)(period >> 8));

#elif (PSG_ACCESS == PSG_INDIRECT)

	u8* ptr = (u8*)&g_PSG_Regs;
	ptr += (chan * 2);
	*ptr = (u8)period;
	*++ptr = (u8)(period >> 8);

#else // if (PSG_ACCESS == PSG_DIRECT)

	u8 reg = (chan * 2);
	Port_Write(PSG_PORT_REG, reg);
	Port_Write(PSG_PORT_WRITE, (u8)period);
	Port_Write(PSG_PORT_REG, ++reg);
	Port_Write(PSG_PORT_WRITE, (u8)(period >> 8));

#endif
}

//-----------------------------------------------------------------------------
// Set the noise period (noise generator control register)
void PSG_SetNoise(u8 period)
{
#if (PSG_ACCESS == PSG_INDIRECT)

	u8* ptr = (u8*)&g_PSG_Regs + PSG_REG_NOISE;
	*ptr = period;

#else // if (PSG_ACCESS == PSG_DIRECT)

	Port_Write(PSG_PORT_REG, PSG_REG_NOISE);
	Port_Write(PSG_PORT_WRITE, period);

#endif
}

//-----------------------------------------------------------------------------
// Setup mixer by enabling tune and noise generators for each channel (mixer control enable register)
void PSG_SetMixer(u8 mix)
{
#if (PSG_ACCESS == PSG_INDIRECT)

	u8* ptr = (u8*)&g_PSG_Regs + PSG_REG_MIXER;
	*ptr = ~mix; // with PSG_INDIRECT bit #6 & #7 are handled in PSG_Apply() function

#else // if (PSG_ACCESS == PSG_DIRECT)

	Port_Write(PSG_PORT_REG, PSG_REG_MIXER);
	Port_Write(PSG_PORT_WRITE, (Port_Read(PSG_PORT_READ) & 0b11000000) | (~mix & 0b00111111)); // Keep the I/O port direction (bits #6 & #7)

#endif
}

//-----------------------------------------------------------------------------
// Set the volume of a given channel (Amplitude control register)
void PSG_SetVolume(u8 chan, u8 vol)
{
#if (PSG_DEVICE_NUM > 1)

	PSG_SetRegister(PSG_REG_AMP_A + chan, vol);

#elif (PSG_ACCESS == PSG_INDIRECT)

	u8* ptr = (u8*)&g_PSG_Regs + PSG_REG_AMP_A;
	ptr += chan;
	*ptr = vol;

#else // if (PSG_ACCESS == PSG_DIRECT)

	Port_Write(PSG_PORT_REG, PSG_REG_AMP_A + chan);
	Port_Write(PSG_PORT_WRITE, vol);

#endif
}

//-----------------------------------------------------------------------------
// Set the envelope period (Envelope priod control register)
void PSG_SetEnvelope(u16 period)
{
#if (PSG_ACCESS == PSG_INDIRECT)

	g_PSG_Regs.Envelope = period;

#else // if (PSG_ACCESS == PSG_DIRECT)

	u8 reg = PSG_REG_ENV;
	Port_Write(PSG_PORT_REG, reg);
	Port_Write(PSG_PORT_WRITE, (u8)period);
	Port_Write(PSG_PORT_REG, ++reg);
	Port_Write(PSG_PORT_WRITE, (u8)(period >> 8));

#endif
}

//-----------------------------------------------------------------------------
// Set the envelope shape (Envelope shape control register)
void PSG_SetShape(u8 shape)
{
#if (PSG_ACCESS == PSG_INDIRECT)

	g_PSG_Regs.Shape = shape;

#else // if (PSG_ACCESS == PSG_DIRECT)

	Port_Write(PSG_PORT_REG, PSG_REG_SHAPE);
	Port_Write(PSG_PORT_WRITE, shape);

#endif
}

//-----------------------------------------------------------------------------
//
void PSG_EnableTone(u8 chan, bool val)
{
#if (PSG_DEVICE_NUM > 1)
	u8 reg = (chan & 0xF0) | PSG_REG_MIXER;
	chan &= 0x0F;
	u8 mix = PSG_GetRegister(reg);
#elif (PSG_ACCESS == PSG_INDIRECT)
	u8 mix = g_PSG_Regs.Mixer;
#else // if (PSG_ACCESS == PSG_DIRECT)
	Port_Write(PSG_PORT_REG, PSG_REG_MIXER);
	u8 mix = Port_Read(PSG_PORT_READ);
#endif

	u8 bit = 1 << chan;
	mix &= ~bit;
	
	if (val == 0)
		mix |= bit;
	
#if (PSG_DEVICE_NUM > 1)
	PSG_SetRegister(reg, mix);
#elif (PSG_ACCESS == PSG_INDIRECT)
	g_PSG_Regs.Mixer = mix;
#else // if (PSG_ACCESS == PSG_DIRECT)
	Port_Write(PSG_PORT_WRITE, mix);
#endif
}

//-----------------------------------------------------------------------------
//
void PSG_EnableNoise(u8 chan, bool val)
{
#if (PSG_DEVICE_NUM > 1)
	u8 reg = (chan & 0xF0) | PSG_REG_MIXER;
	chan &= 0x0F;
	u8 mix = PSG_GetRegister(reg);
#elif (PSG_ACCESS == PSG_INDIRECT)
	u8 mix = g_PSG_Regs.Mixer;
#else // if (PSG_ACCESS == PSG_DIRECT)
	Port_Write(PSG_PORT_REG, PSG_REG_MIXER);
	u8 mix = Port_Read(PSG_PORT_READ);
#endif

	u8 bit = 8 << chan;
	mix &= ~bit;
	
	if (val == 0)
		mix |= bit;
	
#if (PSG_DEVICE_NUM > 1)
	PSG_SetRegister(reg, mix);
#elif (PSG_ACCESS == PSG_INDIRECT)
	g_PSG_Regs.Mixer = mix;
#else // if (PSG_ACCESS == PSG_DIRECT)
	Port_Write(PSG_PORT_WRITE, mix);
#endif
}

//-----------------------------------------------------------------------------
//
void PSG_EnableEnvelope(u8 chan, bool val)
{
#if (PSG_DEVICE_NUM > 1)
	u8 reg = PSG_REG_AMP_A + chan;
	u8 vol = PSG_GetRegister(reg);
#elif (PSG_ACCESS == PSG_INDIRECT)
	u8 vol = g_PSG_Regs.Volume[chan];
#else // if (PSG_ACCESS == PSG_DIRECT)
	Port_Write(PSG_PORT_REG, PSG_REG_AMP_A + chan);
	u8 vol = Port_Read(PSG_PORT_READ);
#endif

	vol &= 0x0F;
	
	if (val != 0)
		vol |= PSG_F_ENV;
	
#if (PSG_DEVICE_NUM > 1)
	PSG_SetRegister(reg, vol);
#elif (PSG_ACCESS == PSG_INDIRECT)
	g_PSG_Regs.Volume[chan] = vol;
#else // if (PSG_ACCESS == PSG_DIRECT)
	Port_Write(PSG_PORT_WRITE, vol);
#endif
}

#endif // (PSG_USE_EXTRA)

//-----------------------------------------------------------------------------
// Silent all the PSG
void PSG_Mute()
{
#if (PSG_DEVICE_NUM > 1)

	u8 reg = PSG_REG_AMP_A;
	loop (i, PSG_DEVICE_NUM * 3)
	{
		#if (PSG_USE_RESUME)
		g_PSG_VolumeBackup[i] = PSG_GetRegister(reg);
		#endif
		PSG_SetRegister(reg, 0);
		if ((++reg & 0x0F) > PSG_REG_AMP_C) // Next PSG
			reg += 0x10 - 3;
	}

#elif (PSG_ACCESS == PSG_INDIRECT)

	loop (i, 3)
	{
		#if (PSG_USE_RESUME)
		g_PSG_VolumeBackup[i] = g_PSG_Regs.Volume[i];
		#endif
		g_PSG_Regs.Volume[i] = 0;
	}

#else // if (PSG_ACCESS == PSG_DIRECT)

	loop (i, 3)
	{
		Port_Write(PSG_PORT_REG, PSG_REG_AMP_A + i);
		#if (PSG_USE_RESUME)
		g_PSG_VolumeBackup[i] = Port_Read(PSG_PORT_READ);
		#endif
		Port_Write(PSG_PORT_WRITE, 0);
	}

#endif
}

#if (PSG_USE_RESUME)
//-----------------------------------------------------------------------------
// Resume PSG sound
void PSG_Resume()
{
#if (PSG_DEVICE_NUM > 1)

	u8 reg = PSG_REG_AMP_A;
	loop (i, PSG_DEVICE_NUM * 3)
	{
		PSG_SetRegister(reg, g_PSG_VolumeBackup[i]);
		if ((++reg & 0x0F) > PSG_REG_AMP_C) // Next PSG
			reg += 0x10 - 3;
	}

#elif (PSG_ACCESS == PSG_INDIRECT)

	loop (i, 3)
	{
		g_PSG_Regs.Volume[i] = g_PSG_VolumeBackup[i];
	}

#else // if (PSG_ACCESS == PSG_DIRECT)

	loop (i, 3)
	{
		Port_Write(PSG_PORT_REG, PSG_REG_AMP_A + i);
		Port_Write(PSG_PORT_WRITE, g_PSG_VolumeBackup[i]);
	}

#endif
}
#endif


#if (PSG_ACCESS == PSG_INDIRECT)
//-----------------------------------------------------------------------------
// Send data to registers #0 to #13 of all the PSG
// @note					Must be executed on each V-Blank interruption
__NAKED void PSG_Apply()
{
	__asm
	// Send the registers buffer of one PSG
	.macro	PSG_APPLY	regs, port_reg, port_write, port_read, end
		// Update mixer register wanted value with I/O 2-bits from the current mixer register value
		ld A,(\regs + PSG_REG_MIXER)
		and 0b00111111	// Keep register value but the higher 2-bits
		ld B,A	// Store in B
		ld A,PSG_REG_MIXER	// Select R#7
		out (\port_reg),A
		in A,(\port_read)	// Read R#7
		and 0b11000000	// Keep the higher 2-bits of R#7
		or B	// Merge
		ld (\regs + PSG_REG_MIXER),A
		// Registers value copy loop
		ld HL,\regs	// Data to copy to PSG registers
		ld C,\port_write	// Setup outi register
		xor A	// Initialize register number
		// R#0-12
		.rept 13
		out (\port_reg),A	// port_reg <- reg_num
		outi	// port_data <- data[i++]
		inc A
		.endr
		// R#13
		out (\port_reg),A	// port_reg <- reg_num
		ld A,(HL)
		and A
		jp M,\end	// don't copy R#13 if value is negative
		out (\port_write),A	// port_data <- data[i]
	\end:
		or 0x80
		ld (HL),A
	.endm

		PSG_APPLY g_PSG_Regs, PSG_PORT_REG, PSG_PORT_WRITE, PSG_PORT_READ, PSG_End
#if (((PSG_CHIP) & PSG_EXTERNAL) && (PSG_EXTERNAL_IDX > 0))
		PSG_APPLY g_PSG2_Regs, P_PSG_EXT_REGS, P_PSG_EXT_DATA, P_PSG_EXT_STAT, PSG2_End
#endif
#if ((PSG_CHIP) & PSG_DARKY)
	#if (PSG_DARKY_IDX == 0)
		PSG_APPLY g_PSG2_Regs, P_DARKY_PSG2_IDX, P_DARKY_PSG2_DATA, P_DARKY_PSG2_READ, PSG2_End
	#elif (PSG_DARKY_IDX == 1)
		PSG_APPLY g_PSG2_Regs, P_DARKY_PSG1_IDX, P_DARKY_PSG1_DATA, P_DARKY_PSG1_READ, PSG2_End
		PSG_APPLY g_PSG3_Regs, P_DARKY_PSG2_IDX, P_DARKY_PSG2_DATA, P_DARKY_PSG2_READ, PSG3_End
	#else
		PSG_APPLY g_PSG3_Regs, P_DARKY_PSG1_IDX, P_DARKY_PSG1_DATA, P_DARKY_PSG1_READ, PSG3_End
		PSG_APPLY g_PSG4_Regs, P_DARKY_PSG2_IDX, P_DARKY_PSG2_DATA, P_DARKY_PSG2_READ, PSG4_End
	#endif
#endif
#if (((PSG_CHIP) & PSG_OPNA) && (PSG_OPNA_IDX > 0))
	#if (PSG_OPNA_IDX == 1)
		PSG_APPLY g_PSG2_Regs, P_OPNA_ADDR0, P_OPNA_DATA0, P_OPNA_DATA0, PSG2_End
	#elif (PSG_OPNA_IDX == 2)
		PSG_APPLY g_PSG3_Regs, P_OPNA_ADDR0, P_OPNA_DATA0, P_OPNA_DATA0, PSG3_End
	#elif (PSG_OPNA_IDX == 3)
		PSG_APPLY g_PSG4_Regs, P_OPNA_ADDR0, P_OPNA_DATA0, P_OPNA_DATA0, PSG4_End
	#else
		PSG_APPLY g_PSG5_Regs, P_OPNA_ADDR0, P_OPNA_DATA0, P_OPNA_DATA0, PSG5_End
	#endif
#endif
		ret
	__endasm;
}

#endif // (PSG_ACCESS == PSG_INDIRECT)

#if (PSG_USE_CHANNEL)
//-----------------------------------------------------------------------------
// Get the current volume of a given channel
u8 PSG_GetChannelVolume(u8 chan)
{
	u8 reg = 0;
	#if (PSG_DEVICE_NUM > 1)
	while (chan >= 3) // PSG in the bits #4 to #7
	{
		chan -= 3;
		reg += 0x10;
	}
	#endif

	u8 off = (PSG_F_TA | PSG_F_NA) << chan; // Tone and noise are disabled when both bits are set
	if ((PSG_GetRegister(reg + PSG_REG_MIXER) & off) == off)
		return 0;

	u8 vol = PSG_GetRegister(reg + PSG_REG_AMP_A + chan);
	if (vol & PSG_F_ENV)
		return 15;
	return vol & 0x0F;
}
#endif

#if (PSG_USE_DETECTION)
//-----------------------------------------------------------------------------
// Check if a given PSG is present: does R#0 keep the values written?
bool PSG_DetectDevice(u8 dev)
{
	#if ((PSG_CHIP) & PSG_INTERNAL)
	if (dev == PSG_INTERNAL_IDX)
		return TRUE;
	#endif

	PSG_Initialize();

	u8 port = g_PSG_Ports[dev] + 1;
	bool ret = FALSE;
	DisableInterrupt(); // R#0 must stay selected
	u8 backup = PSG_ReadDevice(dev, PSG_REG_TONE_A);
	PSG_PortWrite(port, 0xA5);
	if (PSG_ReadDevice(dev, PSG_REG_TONE_A) == 0xA5)
	{
		PSG_PortWrite(port, 0x5A);
		if (PSG_ReadDevice(dev, PSG_REG_TONE_A) == 0x5A)
			ret = TRUE;
	}
	PSG_PortWrite(port, backup);
	EnableInterrupt();
	return ret;
}

//-----------------------------------------------------------------------------
// Get the chips that are present
u8 PSG_GetPresentChips()
{
	u8 chips = 0;
	#if ((PSG_CHIP) & PSG_INTERNAL)
	chips |= PSG_INTERNAL;
	#endif
	#if ((PSG_CHIP) & PSG_EXTERNAL)
	if (PSG_DetectDevice(PSG_EXTERNAL_IDX))
		chips |= PSG_EXTERNAL;
	#endif
	#if ((PSG_CHIP) & PSG_DARKY)
	if (PSG_DetectDevice(PSG_DARKY_IDX))
		chips |= PSG_DARKY;
	#endif
	#if ((PSG_CHIP) & PSG_OPNA)
	if (PSG_DetectDevice(PSG_OPNA_IDX))
		chips |= PSG_OPNA;
	#endif
	return chips;
}
#endif // (PSG_USE_DETECTION)
