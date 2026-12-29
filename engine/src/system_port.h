// ____________________________ 
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄▄           ▄▄ 
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ▀█▄  █ ██  ██▀ ██▀ ▄███ ▄█▄█
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▄▄█▀  ▀██ ▄██  ▀█▄ ▀█▄▄ ██ █
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘        ▀▀
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// I/O Ports
//
// References:
// - http://map.grauw.nl/resources/msx_io_ports.php
// - https://www.msx.org/wiki/I/O_Ports_List
//─────────────────────────────────────────────────────────────────────────────
#pragma once

// Write `value` to the I/O port `port` (a constant)
#define Port_Write(port, value)		__asm__ volatile("out (%0),a" : : "n"(port), "a"((u8)(value)))

// Read the I/O port `port` (a constant)
#define Port_Read(port)				({ u8 __v; __asm__ volatile("in a,(%1)" : "=a"(__v) : "n"(port)); __v; })

//=============================================================================
//
// PSG Ports
//
//=============================================================================

// Internal PSG I/O ports
#define P_PSG_REGS					0xA0   // PSG register write port
#define P_PSG_DATA					0xA1   // PSG value write port
#define P_PSG_STAT					0xA2   // PSG value read port

// External PSG I/O ports
#define P_PSG_EXT_REGS				0x10   // PSG register write port
#define P_PSG_EXT_DATA				0x11   // PSG value write port
#define P_PSG_EXT_STAT				0x12   // PSG value read port

//=============================================================================
//
// OPNA Ports
//
//=============================================================================

// Makoto (OPNA/YM2608) I/O ports
#define P_OPNA_ADDR0				0x14   // Part 0 register index (FM 1-3, SSG, rhythm)
#define P_OPNA_DATA0				0x15   // Part 0 register data
#define P_OPNA_ADDR1				0x16   // Part 1 register index (FM 4-6, ADPCM)
#define P_OPNA_DATA1				0x17   // Part 1 register data
#define P_OPNA_STATUS				0x16   // Status (read)


//=============================================================================
//
// Printer Ports
//
//=============================================================================

//-----------------------------------------------------------------------------
// 0x90								Control port (Read/Write)
//-----------------------------------------------------------------------------
//	7	6	5	4	3	2	1	0
//  						│	└── Write: Strobe
//  						└────── Read: Busy (0=ready, 1=busy)
#define P_LPT_CONTROL				0x90 // Control port

//-----------------------------------------------------------------------------
// 0x91								Data port (Write)
//-----------------------------------------------------------------------------
#define P_LPT_DATA					0x91 // Data port


//=============================================================================
//
// MSX-Music Ports
//
//=============================================================================

// Internal/external MSX-Music I/O ports
#define P_MSXMUSIC_INDEX			0x7C // Register Index
#define P_MSXMUSIC_DATA				0x7D // Register data


//=============================================================================
//
// VDP Ports
//
//=============================================================================

//-----------------------------------------------------------------------------
// 0x98								VRAM data port (Read/Write)
//-----------------------------------------------------------------------------
#define P_VDP_0						0x98			// Primary MSX port for VDP port #0
#define P_VDP_DATA					P_VDP_0			// VRAM data port (read/write)

//-----------------------------------------------------------------------------
// 0x99								General IO port (Read/Write)
//-----------------------------------------------------------------------------
#define P_VDP_1						0x99			// Primary MSX port for VDP port #1
#define P_VDP_REG					P_VDP_1			// Register setup port (write) (bit 7=1 in second write)
#define P_VDP_ADDR					P_VDP_1			// VRAM address port (write) (bit 7=0 in second write, bit 6: read/write access (0=read, 1=write))
#define P_VDP_STAT					P_VDP_1			// Status register port (read)

#if (MSX_VERSION >= MSX_2)

//-----------------------------------------------------------------------------
// 0x9A								Palette access port (Write only)
//-----------------------------------------------------------------------------
#define P_VDP_2						0x9A			// Primary MSX port for VDP port #2 (only v9938/v9958)
#define P_VDP_PAL					P_VDP_2			// Palette access port (write)

//-----------------------------------------------------------------------------
// 0x9B								Indirect register access port (Write only)
//-----------------------------------------------------------------------------
#define P_VDP_3						0x9B			// Primary MSX port for VDP port #3 (only v9938/v9958)
#define P_VDP_IREG					P_VDP_3			// Indirect register access port (write)

#endif // (MSX_VERSION >= MSX_2)


//=============================================================================
//
// PPI Ports
//
//=============================================================================

//-----------------------------------------------------------------------------
// 0xA8								Slot status register (Read/Write)
//-----------------------------------------------------------------------------
//	7	6	5	4	3	2	1	0
//  │	│	│	│	│	│	└───┴── Number of slot to select on page 0 (0000h~3FFFh)
//	│	│	│	│	└───┴────────── Number of slot to select on page 1 (4000h~7FFFh)
//	│	│	└───┴────────────────── Number of slot to select on page 2 (8000h~BFFFh)
//	└───┴────────────────────────── Number of slot to select on page 3 (C000h~FFFFh)
#define	P_PPI_A						0xA8
#define P_PSL_STAT					P_PPI_A

//-----------------------------------------------------------------------------
// 0xA9								keyboard status register (Read/Write)
//-----------------------------------------------------------------------------
#define P_PPI_B						0xA9
#define P_KBD_STAT					P_PPI_B

//-----------------------------------------------------------------------------
// 0xAA								General IO register (Read/Write)
//-----------------------------------------------------------------------------
//	7	6	5	4	3	2	1	0
//  │	│	│	│	└───┴───┴───┴── Row number of specified keyboard matrix to read via port B
//	│	│	│	└────────────────── Data recorder motor (reset to turn on)
//	│	│	└────────────────────── Set to write on tape
//	│	└────────────────────────── Keyboard LED CAPS (reset to turn on)
//	└────────────────────────────── 1, then 0 shortly thereafter to make a clicking sound (used for the keyboard).
#define P_PPI_C						0xAA
#define P_GIO_REGS					P_PPI_C

//-----------------------------------------------------------------------------
// 0xAB								Control register (Write only)
//-----------------------------------------------------------------------------
//	7	6	5	4	3	2	1	0
//  │	│	│	│	│	│	│	└── Bit status to change
//	│	│	│	│	└───┴───┴────── Number of the bit to change at port C of the PPI
//	│	└───┴───┴────────────────── Unused
//	└────────────────────────────── Must be always reset on MSX.
#define P_PPI_MODE					0xAB
#define P_PPI_REGS					P_PPI_MODE


//=============================================================================
//
// RTC Ports
//
//=============================================================================

#define P_RTC_ADDR					0xB4   // RTC address
#define P_RTC_DATA					0xB5   // RTC data


//=============================================================================
//
// MSX-Audio Ports
//
//=============================================================================

// Primary MSX-Audio I/O ports
#define P_MSXAUDIO_INDEX			0xC0 // Register Index
#define P_MSXAUDIO_DATA				0xC1 // Register data

// Secondary MSX-Audio I/O ports
#define P_MSXAUDIO_INDEX2			0xC2 // Register Index
#define P_MSXAUDIO_DATA2			0xC3 // Register data

// Moonsound (OPL4/YMF278) FM I/O ports
#define P_OPL4_ADDR0				0xC4 // Part 0 register index
#define P_OPL4_DATA0				0xC5 // Part 0 register data
#define P_OPL4_ADDR1				0xC6 // Part 1 register index
#define P_OPL4_DATA1				0xC7 // Part 1 register data
#define P_OPL4_STATUS				0xC4 // Status (read)

// Moonsound (OPL4/YMF278) wave I/O ports
#define P_OPL4_WAV_ADDR				0x7E // Wave register index
#define P_OPL4_WAV_DATA				0x7F // Wave register data


//=============================================================================
//
// Kanji-ROM Ports
//
//=============================================================================
		
// Kanji Level 1 I/O ports
#define P_KANJI_LEVEL1_LOW				0xD8 // Register Index
#define P_KANJI_LEVEL1_HIGH				0xD9 // Register data

// Kanji Level 2 I/O ports
#define P_KANJI_LEVEL2_LOW				0xDA // Register Index
#define P_KANJI_LEVEL2_HIGH				0xDB // Register data


//=============================================================================
//
// System Timer Ports
//
//=============================================================================
		
// Kanji Level 1 I/O ports
#define P_TIMER_LOW						0xE6 // Timer lower 8 bits

#define P_TIMER_HIGH					0xE7 // Timer higher 8 bits
