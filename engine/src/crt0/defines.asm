// ____________________________
// ██▀███▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄       ▄▄   ▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██ ▀ ██▄▀ ██▀ █ ██
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▀█▄▀ ██   ▀█▄ ▀▄█▀
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC-BY-AS license
//─────────────────────────────────────────────────────────────────────────────
// crt0 shared defines (C preprocessor, for the crt0 .asm files)
//─────────────────────────────────────────────────────────────────────────────
#pragma once

//-----------------------------------------------------------------------------
// I/O ports
#define PPI_A				0xA8
#define PPI_B				0xA9
#define PPI_C				0xAA
#define PPI_MODE			0xAB
#define VDP_S				0x99
#define VDP_A				0x99
#define V9_P06				0x66

//-----------------------------------------------------------------------------
// BIOS routines
#define WRSLT				0x0014	// Writes a value to an address in another slot
#define ENASLT				0x0024	// Switches indicated slot at indicated page on perpetually
#define ROMVER				0x002B	// Basic ROM version
#define MSXVER				0x002D	// MSX version number
#define INITXT				0x006C	// Switches to SCREEN 0
#define SETTXT				0x0078	// Switches VDP to SCREEN 0 mode
#define CHGET				0x009F	// One character input (waiting)
#define CHPUT				0x00A2	// Displays one character
#define CLS					0x00C3	// Clears the screen
#define RSLREG				0x0138	// Reads the primary slot register

//-----------------------------------------------------------------------------
// System variables
#define LINL40				0xF3AE
#define HIMEM				0xFC4A
#define EXPTBL				0xFCC1
#define H_STKE				0xFEDA
#define SLTSL				0xFFFF

//-----------------------------------------------------------------------------
// MSX-DOS
#define BDOS				0x0005	// MSX-DOS function call
#define DOS_TPA				0x0006	// Top of the TPA
#define DOS_TERM0			0x00	// Program terminate (MSX-DOS 1)
#define DOS_TERM			0x62	// Terminate with error code (MSX-DOS 2)
#define SETRAM				0xF36B	// Disk ROM: RAM in page 1
#define BOOT_BDOS			0xF37D	// Disk ROM function call (before MSX-DOS is loaded)
#define DOS_DIRIO			0x06
#define DOS_DIRIN			0x07
#define DOS_FOPEN			0x0F
#define DOS_SETDTA			0x1A
#define DOS_RDBLK			0x27

//-----------------------------------------------------------------------------
// MSX versions
#define MSX1				0		// MSX 1
#define MSX2				1		// MSX 2
#define MSX2P				2		// MSX 2+
#define MSXTR				3		// MSX turbo R
#define MSX2PP				4		// MSX 2++
#define MSX2S				5		// MSX 2#

//-----------------------------------------------------------------------------
// Keys of the keyboard row 7
#define KEY_F4				0b00000001
#define KEY_F5				0b00000010
#define KEY_ESC				0b00000100
#define KEY_TAB				0b00001000
#define KEY_STOP			0b00010000
#define KEY_BS				0b00100000
#define KEY_SELECT			0b01000000
#define KEY_RETURN			0b10000000

//-----------------------------------------------------------------------------
// ROM mappers (same values as config_option.h)
#define ROM_PLAIN			0		// Plain ROM (no mapper)
#define ROM_MAPPER_8K		2		// Mapper 8 KB
#define ROM_ASCII8			2		//  ASCII-8 mapper
#define ROM_KONAMI			3		//  Konami without SCC mapper
#define ROM_KONAMI_SCC		4		//  Konami with SCC mapper
#define ROM_NEO8			5		//  NEO-8 mapper
#define ROM_YAMANOOTO		6		//  Yamanooto mapper
#define ROM_POPOLON			7		//  Popolon SCC mapper
#define ROM_MAPPER_16K		10		// Mapper 16 KB
#define ROM_ASCII16			10		//  ASCII-16 mmaper
#define ROM_NEO16			11		//  NEO-16 mapper
#define ROM_ASCII16X		12		//  ASCII16-X mmaper

//-----------------------------------------------------------------------------
// Yamanooto registers
#define YAMA_ENAR			0x7FFF		// Features enable register
#define YAMA_ENAR_REGEN		0b00000001	// Registers enable
#define YAMA_ENAR_WREN		0b00010000	// Write enable (flash ROM)
#define YAMA_OFFR			0x7FFE		// Mapper offset register
#define YAMA_CFGR			0x7FFD		// Configuration and control register
#define YAMA_CFGR_MDIS		0b00000001	// Disable mapping
#define YAMA_CFGR_ECHO		0b00000010	// Built-in PSG answers the internal PSG port too
#define YAMA_CFGR_ROMDIS	0b00000100	// Disable access to flash ROM
#define YAMA_CFGR_K4		0b00001000	// Konami4 configuration instead of Konami5 (SCC)

//-----------------------------------------------------------------------------
// Popolon SCC registers
#define POPOLON_OFF			0x3800		// Mapper 16-bit offset register
#define POPOLON_CFGR		0x3804		// Configuration register
#define POPOLON_CFGR_OE		0b00000000	// Offset enable (default mode)
#define POPOLON_CFGR_OD		0b00000001	// Offset disable

//-----------------------------------------------------------------------------
// ISR types
#define ISR_NONE			0		// No ISR
#define ISR_ALL				1		// Handle any interruption
#define ISR_VBLANK			2		// V-blank handler (V9938 or V9958)
#define ISR_VHBLANK			3		// V-blank and h-blank handler (V9958)
#define ISR_V9990			4		// V-blank, h-blank and command end handler (V9990)

//-----------------------------------------------------------------------------
// Install ISR in RAM; either in page 0 (with optional code/data copy there) or in page 3 to use with IM2
#define RAMISR_NONE			0		// Don't install ISR in RAM
#define RAMISR_PAGE0		1		// Install ISR in page 0
#define RAMISR_SEGMENT0		2		// Install ISR and segment data (for mapped-ROM) in page 0
#define RAMISR_PAGE3		3		// Install ISR in page 3 (to use with IM2)

//-----------------------------------------------------------------------------
// Check for ROM boot skipping if a given key is pressed
#define SKIP_NONE			0		// Don't skip the ROM boot
#define SKIP_ALL			1		// Skip the ROM boot and go directly to BASIC or MSX-DOS
#define SKIP_DELAY			2		// Skip the delay boot and start the ROM program immediately

//-----------------------------------------------------------------------------
// Project values: the -D options of engine/msxgl.mk
#define STR2(a)				#a
#define STR(a)				STR2(a)

// CHECK_VERSION: the boot checks for the first MSX of MACHINE
#define MACHINE_1			MSX1
#define MACHINE_2			MSX2
#define MACHINE_12			MSX1
#define MACHINE_2P			MSX2P
#define MACHINE_22P			MSX2
#define MACHINE_122P		MSX1
#define MACHINE_TR			MSXTR
#define MACHINE_0			MSX2P
#define MACHINE_2PP			MSX2PP
#define MACHINE_OF2(m)		MACHINE_##m
#define MACHINE_OF(m)		MACHINE_OF2(m)
#if CHECK_VERSION
	#define CHECK_MSX		MACHINE_OF(MACHINE)
#endif

// The ROM signature of the target (ROM_SIGN_TEXT), when asked or forced
#if ROM_SIGNATURE || ROM_FORCESIGN
	#define ROM_SIGN		ROM_SIGN_TEXT
#endif

//-----------------------------------------------------------------------------
// Default values
#ifndef ADDR_BOOT
	#define ADDR_BOOT		0x4000		// Program start address
#endif
#ifndef ROM_MAPPER
	#define ROM_MAPPER		ROM_PLAIN	// ROM type
#endif
#ifndef ROM_SKIP
	#define ROM_SKIP		SKIP_NONE	// Skip boot with a key press
#endif
#ifndef ROM_SKIP_KEY
	#define ROM_SKIP_KEY	KEY_ESC		// Skip key to check
#endif
#ifndef ROM_DELAY
	#define ROM_DELAY		0			// Delay boot using STKE hook (for using BDOS for example)
#endif
#ifndef ROM_BCALL
	#define ROM_BCALL		0			// Add banked call trampoline
#endif
#ifndef ROM_ISR
	#define ROM_ISR			ISR_VBLANK	// ISR type
#endif
#ifndef ROM_RAMISR
	#define ROM_RAMISR		RAMISR_NONE	// Install ISR in RAM's page 0
#endif
#ifndef ISR_SET_S0
	#define ISR_SET_S0		0			// Reset status register to S#0 in ISR
#endif
#ifndef APP_SIGN
	#define APP_SIGN		0			// Add application signature
#endif
#ifndef APP_COMPANY
	#define APP_COMPANY		GL			// Creator/group/company (2 characters)
#endif
#ifndef APP_ID
	#define APP_ID			00			// Application (2 characters)
#endif
#ifndef DOS_PARSEARG
	#define DOS_PARSEARG	0			// Parse MSX-DOS command-line arguments
#endif
#ifndef DOS_ISR
	#define DOS_ISR			0			// Install ISR for MSX-DOS
#endif
#ifndef CHECK_MSX
	#define CHECK_MSX		MSX1		// Minimum MSX version required
#endif
#ifndef BIOS_RELEASE
	#define BIOS_RELEASE	0			// Event called before BIOS is released
#endif

//-----------------------------------------------------------------------------
// Bank switching addresses of the ROM mappers
#if ROM_MAPPER == ROM_ASCII8
	#define BANK0_ADDR		0x6000
	#define BANK1_ADDR		0x6800
	#define BANK2_ADDR		0x7000
	#define BANK3_ADDR		0x7800
	#define BANKED_ADDR		BANK2_ADDR
#elif ROM_MAPPER == ROM_ASCII16
	#define BANK0_ADDR		0x6000
	#define BANK1_ADDR		0x77FF
	#define BANKED_ADDR		BANK1_ADDR
#elif ROM_MAPPER == ROM_KONAMI
	#define BANK1_ADDR		0x6000
	#define BANK2_ADDR		0x8000
	#define BANK3_ADDR		0xA000
	#define BANKED_ADDR		BANK2_ADDR
#elif ROM_MAPPER == ROM_KONAMI_SCC || ROM_MAPPER == ROM_YAMANOOTO || ROM_MAPPER == ROM_POPOLON
	#define BANK0_ADDR		0x5000
	#define BANK1_ADDR		0x7000
	#define BANK2_ADDR		0x9000
	#define BANK3_ADDR		0xB000
	#define BANKED_ADDR		BANK2_ADDR
#elif ROM_MAPPER == ROM_NEO8
	#define BANK0_ADDR		0x5000
	#define BANK1_ADDR		0x5800
	#define BANK2_ADDR		0x6000
	#define BANK3_ADDR		0x6800
	#define BANK4_ADDR		0x7000
	#define BANK5_ADDR		0x7800
	#define BANKED_ADDR		BANK4_ADDR
#elif ROM_MAPPER == ROM_NEO16
	#define BANK0_ADDR		0x5000
	#define BANK1_ADDR		0x6000
	#define BANK2_ADDR		0x7000
	#define BANKED_ADDR		BANK2_ADDR
#elif ROM_MAPPER == ROM_ASCII16X
	#define BANK0_ADDR		0x6000
	#define BANK1_ADDR		0x7000
	#define BANKED_ADDR		BANK1_ADDR
#endif
