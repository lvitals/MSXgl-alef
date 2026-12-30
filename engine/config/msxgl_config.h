// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄▄                ▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ▀█▄  ▄▀██ ▄█▄█ ██▀▄ ██  ▄███
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▄▄█▀ ▀▄██ ██ █ ██▀  ▀█▄ ▀█▄▄
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘                 ▀▀
//  Library configuration
//─────────────────────────────────────────────────────────────────────────────
#pragma once

//-----------------------------------------------------------------------------
// MACHINE
//-----------------------------------------------------------------------------
// The options that change with the target machine (MSX_VERSION, from the
// MACHINE of the project). Each option can be given by the project instead
// (OPTIONS in its Makefile: -DNAME=value).

#if (MSX_VERSION == MSX_1) // MSX1
	#ifndef VDP_VRAM_ADDR
		#define VDP_VRAM_ADDR				VDP_VRAM_ADDR_14
	#endif
	#ifndef VDP_UNIT
		#define VDP_UNIT					VDP_UNIT_U8
	#endif
	#ifndef VDP_USE_MODE_T2
		#define VDP_USE_MODE_T2				FALSE	// MSX2		Screen 0 Width 80
	#endif
	#ifndef VDP_USE_MODE_G3
		#define VDP_USE_MODE_G3				FALSE	// MSX2		Screen 4
	#endif
	#ifndef VDP_USE_MODE_G4
		#define VDP_USE_MODE_G4				FALSE	// MSX2		Screen 5
	#endif
	#ifndef VDP_USE_MODE_G5
		#define VDP_USE_MODE_G5				FALSE	// MSX2		Screen 6
	#endif
	#ifndef VDP_USE_MODE_G6
		#define VDP_USE_MODE_G6				FALSE	// MSX2		Screen 7
	#endif
	#ifndef VDP_USE_MODE_G7
		#define VDP_USE_MODE_G7				FALSE	// MSX2/2+	Screen 8, 10, 11 & 12
	#endif
	#ifndef VDP_USE_PALETTE16
		#define VDP_USE_PALETTE16			FALSE	// Use 16 entries palette (use only 15 entries otherwise)
	#endif
	#ifndef PRINT_USE_BITMAP
		#define PRINT_USE_BITMAP			FALSE	// Allow use of Bitmap font (G4-G7)
	#endif
	#ifndef PRINT_USE_VRAM
		#define PRINT_USE_VRAM				FALSE	// Allow use of VRAM stored font (G4-G7)
	#endif
	#ifndef PRINT_USE_SPRITE
		#define PRINT_USE_SPRITE			FALSE	// Allow use of Sprite font (G3-G7)
	#endif
	#ifndef PRINT_USE_FX_SHADOW
		#define PRINT_USE_FX_SHADOW			FALSE	// [Bitmap] Allow use of text shadow
	#endif
	#ifndef PRINT_USE_FX_OUTLINE
		#define PRINT_USE_FX_OUTLINE		FALSE	// [Bitmap] Allow use of text outline
	#endif
	#ifndef PRINT_SKIP_SPACE
		#define PRINT_SKIP_SPACE			FALSE	// Skill space character
	#endif
	#ifndef PRINT_COLOR_NUM
		#define PRINT_COLOR_NUM				8		// 1 color per line
	#endif
	#ifndef PRINT_WIDTH
		#define PRINT_WIDTH					PRINT_WIDTH_1
	#endif
	#ifndef PRINT_HEIGHT
		#define PRINT_HEIGHT				PRINT_HEIGHT_1
	#endif
	#ifndef PAWN_BORDER_EVENT
		#define PAWN_BORDER_EVENT			(PAWN_BORDER_DOWN|PAWN_BORDER_RIGHT)
	#endif
	#ifndef PAWN_BORDER_BLOCK
		#define PAWN_BORDER_BLOCK			(PAWN_BORDER_UP|PAWN_BORDER_LEFT)
	#endif
	#ifndef PAWN_BORDER_MAX_Y
		#define PAWN_BORDER_MAX_Y			191		// Low border Y coordinate
	#endif
	#ifndef PAWN_TILEMAP_HEIGHT
		#define PAWN_TILEMAP_HEIGHT			24		// Height of the tiles map
	#endif
	#ifndef PAWN_TILEMAP_SRC
		#define PAWN_TILEMAP_SRC			PAWN_TILEMAP_SRC_VRAM
	#endif
	#ifndef PAWN_SPT_MODE
		#define PAWN_SPT_MODE				PAWN_SPT_MODE_MSX1
	#endif
	#ifndef MENU_FRAME_X
		#define MENU_FRAME_X				0		// Frame position X
	#endif
	#ifndef MENU_FRAME_WIDTH
		#define MENU_FRAME_WIDTH			32		// Frame width
	#endif
	#ifndef MENU_VALUE_X
		#define MENU_VALUE_X				14		// Item value X position
	#endif
	#ifndef SCROLL_ADJUST
		#define SCROLL_ADJUST				FALSE	// Global ajustement
	#endif
	#ifndef SCROLL_ADJUST_SPLIT
		#define SCROLL_ADJUST_SPLIT			FALSE	// Destination windows ajustement using screen split
	#endif
	#ifndef SCROLL_MASK
		#define SCROLL_MASK					FALSE	// Use sprite to mask
	#endif
	#ifndef ARKOS_BUFFER_ADDR
		#define ARKOS_BUFFER_ADDR			0xC100	// Replayer working area address in RAM
	#endif
#elif (MSX_VERSION & MSX_TR) // MSX turbo R
	#ifndef VDP_VRAM_ADDR
		#define VDP_VRAM_ADDR				VDP_VRAM_ADDR_17
	#endif
	#ifndef VDP_UNIT
		#define VDP_UNIT					VDP_UNIT_X16
	#endif
	#ifndef VDP_USE_MODE_T2
		#define VDP_USE_MODE_T2				TRUE	// MSX2		Screen 0 Width 80
	#endif
	#ifndef VDP_USE_MODE_G3
		#define VDP_USE_MODE_G3				TRUE	// MSX2		Screen 4
	#endif
	#ifndef VDP_USE_MODE_G4
		#define VDP_USE_MODE_G4				TRUE	// MSX2		Screen 5
	#endif
	#ifndef VDP_USE_MODE_G5
		#define VDP_USE_MODE_G5				TRUE	// MSX2		Screen 6
	#endif
	#ifndef VDP_USE_MODE_G6
		#define VDP_USE_MODE_G6				TRUE	// MSX2		Screen 7
	#endif
	#ifndef VDP_USE_MODE_G7
		#define VDP_USE_MODE_G7				TRUE	// MSX2/2+	Screen 8, 10, 11 & 12
	#endif
	#ifndef VDP_USE_PALETTE16
		#define VDP_USE_PALETTE16			TRUE	// Use 16 entries palette (use only 15 entries otherwise)
	#endif
	#ifndef PRINT_USE_BITMAP
		#define PRINT_USE_BITMAP			TRUE	// Allow use of Bitmap font (G4-G7)
	#endif
	#ifndef PRINT_USE_VRAM
		#define PRINT_USE_VRAM				TRUE	// Allow use of VRAM stored font (G4-G7)
	#endif
	#ifndef PRINT_USE_SPRITE
		#define PRINT_USE_SPRITE			TRUE	// Allow use of Sprite font (G3-G7)
	#endif
	#ifndef PRINT_USE_FX_SHADOW
		#define PRINT_USE_FX_SHADOW			TRUE	// [Bitmap] Allow use of text shadow
	#endif
	#ifndef PRINT_USE_FX_OUTLINE
		#define PRINT_USE_FX_OUTLINE		TRUE	// [Bitmap] Allow use of text outline
	#endif
	#ifndef PRINT_SKIP_SPACE
		#define PRINT_SKIP_SPACE			TRUE	// Skill space character
	#endif
	#ifndef PRINT_COLOR_NUM
		#define PRINT_COLOR_NUM				12		// 1 color per line
	#endif
	#ifndef PRINT_WIDTH
		#define PRINT_WIDTH					PRINT_WIDTH_X
	#endif
	#ifndef PRINT_HEIGHT
		#define PRINT_HEIGHT				PRINT_HEIGHT_X
	#endif
	#ifndef PAWN_BORDER_EVENT
		#define PAWN_BORDER_EVENT			(PAWN_BORDER_UP|PAWN_BORDER_DOWN|PAWN_BORDER_LEFT|PAWN_BORDER_RIGHT)
	#endif
	#ifndef PAWN_BORDER_BLOCK
		#define PAWN_BORDER_BLOCK			(PAWN_BORDER_UP|PAWN_BORDER_DOWN|PAWN_BORDER_LEFT|PAWN_BORDER_RIGHT)
	#endif
	#ifndef PAWN_BORDER_MAX_Y
		#define PAWN_BORDER_MAX_Y			211		// Low border Y coordinate
	#endif
	#ifndef PAWN_TILEMAP_HEIGHT
		#define PAWN_TILEMAP_HEIGHT			27		// Height of the tiles map
	#endif
	#ifndef PAWN_TILEMAP_SRC
		#define PAWN_TILEMAP_SRC			PAWN_TILEMAP_SRC_RAM
	#endif
	#ifndef PAWN_SPT_MODE
		#define PAWN_SPT_MODE				PAWN_SPT_MODE_MSX2
	#endif
	#ifndef MENU_FRAME_X
		#define MENU_FRAME_X				4		// Frame position X
	#endif
	#ifndef MENU_FRAME_WIDTH
		#define MENU_FRAME_WIDTH			26		// Frame width
	#endif
	#ifndef MENU_VALUE_X
		#define MENU_VALUE_X				15		// Item value X position
	#endif
	#ifndef SCROLL_ADJUST
		#define SCROLL_ADJUST				TRUE	// Global ajustement
	#endif
	#ifndef SCROLL_ADJUST_SPLIT
		#define SCROLL_ADJUST_SPLIT			TRUE	// Destination windows ajustement using screen split
	#endif
	#ifndef SCROLL_MASK
		#define SCROLL_MASK					TRUE	// Use sprite to mask
	#endif
	#ifndef ARKOS_BUFFER_ADDR
		#define ARKOS_BUFFER_ADDR			0xF000	// Replayer working area address in RAM
	#endif
#elif (MSX_VERSION & MSX_2P) // MSX2+, MSX0 and MSX2++
	#ifndef VDP_VRAM_ADDR
		#define VDP_VRAM_ADDR				VDP_VRAM_ADDR_17
	#endif
	#ifndef VDP_UNIT
		#define VDP_UNIT					VDP_UNIT_X16
	#endif
	#ifndef VDP_USE_MODE_T2
		#define VDP_USE_MODE_T2				TRUE	// MSX2		Screen 0 Width 80
	#endif
	#ifndef VDP_USE_MODE_G3
		#define VDP_USE_MODE_G3				TRUE	// MSX2		Screen 4
	#endif
	#ifndef VDP_USE_MODE_G4
		#define VDP_USE_MODE_G4				TRUE	// MSX2		Screen 5
	#endif
	#ifndef VDP_USE_MODE_G5
		#define VDP_USE_MODE_G5				TRUE	// MSX2		Screen 6
	#endif
	#ifndef VDP_USE_MODE_G6
		#define VDP_USE_MODE_G6				TRUE	// MSX2		Screen 7
	#endif
	#ifndef VDP_USE_MODE_G7
		#define VDP_USE_MODE_G7				TRUE	// MSX2/2+	Screen 8, 10, 11 & 12
	#endif
	#ifndef VDP_USE_PALETTE16
		#define VDP_USE_PALETTE16			TRUE	// Use 16 entries palette (use only 15 entries otherwise)
	#endif
	#ifndef PRINT_USE_BITMAP
		#define PRINT_USE_BITMAP			TRUE	// Allow use of Bitmap font (G4-G7)
	#endif
	#ifndef PRINT_USE_VRAM
		#define PRINT_USE_VRAM				TRUE	// Allow use of VRAM stored font (G4-G7)
	#endif
	#ifndef PRINT_USE_SPRITE
		#define PRINT_USE_SPRITE			TRUE	// Allow use of Sprite font (G3-G7)
	#endif
	#ifndef PRINT_USE_FX_SHADOW
		#define PRINT_USE_FX_SHADOW			TRUE	// [Bitmap] Allow use of text shadow
	#endif
	#ifndef PRINT_USE_FX_OUTLINE
		#define PRINT_USE_FX_OUTLINE		TRUE	// [Bitmap] Allow use of text outline
	#endif
	#ifndef PRINT_SKIP_SPACE
		#define PRINT_SKIP_SPACE			TRUE	// Skill space character
	#endif
	#ifndef PRINT_COLOR_NUM
		#define PRINT_COLOR_NUM				12		// 1 color per line
	#endif
	#ifndef PRINT_WIDTH
		#define PRINT_WIDTH					PRINT_WIDTH_X
	#endif
	#ifndef PRINT_HEIGHT
		#define PRINT_HEIGHT				PRINT_HEIGHT_X
	#endif
	#ifndef PAWN_BORDER_EVENT
		#define PAWN_BORDER_EVENT			(PAWN_BORDER_UP|PAWN_BORDER_DOWN|PAWN_BORDER_LEFT|PAWN_BORDER_RIGHT)
	#endif
	#ifndef PAWN_BORDER_BLOCK
		#define PAWN_BORDER_BLOCK			(PAWN_BORDER_UP|PAWN_BORDER_DOWN|PAWN_BORDER_LEFT|PAWN_BORDER_RIGHT)
	#endif
	#ifndef PAWN_BORDER_MAX_Y
		#define PAWN_BORDER_MAX_Y			211		// Low border Y coordinate
	#endif
	#ifndef PAWN_TILEMAP_HEIGHT
		#define PAWN_TILEMAP_HEIGHT			27		// Height of the tiles map
	#endif
	#ifndef PAWN_TILEMAP_SRC
		#define PAWN_TILEMAP_SRC			PAWN_TILEMAP_SRC_RAM
	#endif
	#ifndef PAWN_SPT_MODE
		#define PAWN_SPT_MODE				PAWN_SPT_MODE_MSX2
	#endif
	#ifndef MENU_FRAME_X
		#define MENU_FRAME_X				4		// Frame position X
	#endif
	#ifndef MENU_FRAME_WIDTH
		#define MENU_FRAME_WIDTH			26		// Frame width
	#endif
	#ifndef MENU_VALUE_X
		#define MENU_VALUE_X				15		// Item value X position
	#endif
	#ifndef SCROLL_ADJUST
		#define SCROLL_ADJUST				TRUE	// Global ajustement
	#endif
	#ifndef SCROLL_ADJUST_SPLIT
		#define SCROLL_ADJUST_SPLIT			TRUE	// Destination windows ajustement using screen split
	#endif
	#ifndef SCROLL_MASK
		#define SCROLL_MASK					TRUE	// Use sprite to mask
	#endif
	#ifndef ARKOS_BUFFER_ADDR
		#define ARKOS_BUFFER_ADDR			0xF000	// Replayer working area address in RAM
	#endif
#else // MSX2
	#ifndef VDP_VRAM_ADDR
		#define VDP_VRAM_ADDR				VDP_VRAM_ADDR_17
	#endif
	#ifndef VDP_UNIT
		#define VDP_UNIT					VDP_UNIT_X16
	#endif
	#ifndef VDP_USE_MODE_T2
		#define VDP_USE_MODE_T2				TRUE	// MSX2		Screen 0 Width 80
	#endif
	#ifndef VDP_USE_MODE_G3
		#define VDP_USE_MODE_G3				TRUE	// MSX2		Screen 4
	#endif
	#ifndef VDP_USE_MODE_G4
		#define VDP_USE_MODE_G4				TRUE	// MSX2		Screen 5
	#endif
	#ifndef VDP_USE_MODE_G5
		#define VDP_USE_MODE_G5				TRUE	// MSX2		Screen 6
	#endif
	#ifndef VDP_USE_MODE_G6
		#define VDP_USE_MODE_G6				TRUE	// MSX2		Screen 7
	#endif
	#ifndef VDP_USE_MODE_G7
		#define VDP_USE_MODE_G7				TRUE	// MSX2/2+	Screen 8, 10, 11 & 12
	#endif
	#ifndef VDP_USE_PALETTE16
		#define VDP_USE_PALETTE16			TRUE	// Use 16 entries palette (use only 15 entries otherwise)
	#endif
	#ifndef PRINT_USE_BITMAP
		#define PRINT_USE_BITMAP			TRUE	// Allow use of Bitmap font (G4-G7)
	#endif
	#ifndef PRINT_USE_VRAM
		#define PRINT_USE_VRAM				TRUE	// Allow use of VRAM stored font (G4-G7)
	#endif
	#ifndef PRINT_USE_SPRITE
		#define PRINT_USE_SPRITE			TRUE	// Allow use of Sprite font (G3-G7)
	#endif
	#ifndef PRINT_USE_FX_SHADOW
		#define PRINT_USE_FX_SHADOW			TRUE	// [Bitmap] Allow use of text shadow
	#endif
	#ifndef PRINT_USE_FX_OUTLINE
		#define PRINT_USE_FX_OUTLINE		TRUE	// [Bitmap] Allow use of text outline
	#endif
	#ifndef PRINT_SKIP_SPACE
		#define PRINT_SKIP_SPACE			TRUE	// Skill space character
	#endif
	#ifndef PRINT_COLOR_NUM
		#define PRINT_COLOR_NUM				12		// 1 color per line
	#endif
	#ifndef PRINT_WIDTH
		#define PRINT_WIDTH					PRINT_WIDTH_X
	#endif
	#ifndef PRINT_HEIGHT
		#define PRINT_HEIGHT				PRINT_HEIGHT_X
	#endif
	#ifndef PAWN_BORDER_EVENT
		#define PAWN_BORDER_EVENT			(PAWN_BORDER_UP|PAWN_BORDER_DOWN|PAWN_BORDER_LEFT|PAWN_BORDER_RIGHT)
	#endif
	#ifndef PAWN_BORDER_BLOCK
		#define PAWN_BORDER_BLOCK			(PAWN_BORDER_UP|PAWN_BORDER_DOWN|PAWN_BORDER_LEFT|PAWN_BORDER_RIGHT)
	#endif
	#ifndef PAWN_BORDER_MAX_Y
		#define PAWN_BORDER_MAX_Y			211		// Low border Y coordinate
	#endif
	#ifndef PAWN_TILEMAP_HEIGHT
		#define PAWN_TILEMAP_HEIGHT			27		// Height of the tiles map
	#endif
	#ifndef PAWN_TILEMAP_SRC
		#define PAWN_TILEMAP_SRC			PAWN_TILEMAP_SRC_RAM
	#endif
	#ifndef PAWN_SPT_MODE
		#define PAWN_SPT_MODE				PAWN_SPT_MODE_MSX2
	#endif
	#ifndef MENU_FRAME_X
		#define MENU_FRAME_X				4		// Frame position X
	#endif
	#ifndef MENU_FRAME_WIDTH
		#define MENU_FRAME_WIDTH			26		// Frame width
	#endif
	#ifndef MENU_VALUE_X
		#define MENU_VALUE_X				15		// Item value X position
	#endif
	#ifndef SCROLL_ADJUST
		#define SCROLL_ADJUST				TRUE	// Global ajustement
	#endif
	#ifndef SCROLL_ADJUST_SPLIT
		#define SCROLL_ADJUST_SPLIT			TRUE	// Destination windows ajustement using screen split
	#endif
	#ifndef SCROLL_MASK
		#define SCROLL_MASK					TRUE	// Use sprite to mask
	#endif
	#ifndef ARKOS_BUFFER_ADDR
		#define ARKOS_BUFFER_ADDR			0xF000	// Replayer working area address in RAM
	#endif
#endif

//-----------------------------------------------------------------------------
// BUILD
//-----------------------------------------------------------------------------

// Target
// - TARGET_ROM_8K					8 KB ROM in page 1 (4000h ~ 5FFFh)
// - TARGET_ROM_8K_P2				8 KB ROM in page 2 (8000h ~ 9FFFh)
// - TARGET_ROM_16K					16 KB ROM in page 1 (4000h ~ 7FFFh)
// - TARGET_ROM_16K_P2				16 KB ROM in page 2 (8000h ~ BFFFh)
// - TARGET_ROM_32K					32 KB ROM in page 1&2 (4000h ~ BFFFh)
// - TARGET_ROM_48K					48 KB ROM in page 0-2 (0000h ~ BFFFh)
// - TARGET_ROM_48K_ISR				48 KB ROM in page 0-2 (0000h ~ BFFFh) with ISR replacement
// - TARGET_ROM_64K					64 KB ROM in page 0-3 (0000h ~ FFFFh)
// - TARGET_ROM_64K_ISR				64 KB ROM in page 0-3 (0000h ~ FFFFh) with ISR replacement
// - TARGET_ROM_ASCII8				ASCII-8: 8KB segments for a total of 64 KB to 2 MB
// - TARGET_ROM_ASCII16				ASCII-16: 16KB segments for a total of 64 KB to 4 MB
// - TARGET_ROM_KONAMI				Konami MegaROM (aka Konami4): 8 KB segments for a total of 64 KB to 2 MB
// - TARGET_ROM_KONAMI_SCC			Konami MegaROM SCC (aka Konami5): 8 KB segments for a total of 64 KB to 2 MB
// - TARGET_DOS1					MSX-DOS 1 program (starting at 0100h)
// - TARGET_DOS2					MSX-DOS 2 program (starting at 0100h)
// - TARGET_DOS0					Direct program boot from disk (starting at 0100h)
// - TARGET_BIN						BASIC binary program (starting at 8000h)
// - TARGET_BIN_USR					BASIC USR binary driver (starting at C000h)
// TARGET is defined by the build tool

// MSX version
// - MSX_1 ........................ MSX1
// - MSX_2 ........................ MSX2
// - MSX_12 ....................... MSX1 and 2 (support each)
// - MSX_2K ....................... Korean MSX2 (SC9 support)
// - MSX_2P ....................... MSX2+
// - MSX_22P ...................... MSX2 and 2+ (support each)
// - MSX_122P ..................... MSX1, 2 and 2+ (support each)
// - MSX_0 ........................ MSX0 (MSX2+)
// - MSX_TR ....................... MSX turbo R
// - MSX_3 ........................ MSX3
// MSX_VERSION is defined by the build tool

//-----------------------------------------------------------------------------
// BIOS MODULE
//-----------------------------------------------------------------------------

// Default slot BIOS access
// - BIOS_CALL_DIRECT ............. Use direct access to Bios routines (ROM slot must be selected in corresponding page)
// - BIOS_CALL_INTERSLOT .......... Use inter-slot access to Bios routines (through CALSLT routine)
#ifndef BIOS_CALL_MAINROM
	#define BIOS_CALL_MAINROM			BIOS_CALL_DIRECT
#endif
#ifndef BIOS_CALL_SUBROM
	#define BIOS_CALL_SUBROM			BIOS_CALL_INTERSLOT
#endif
#ifndef BIOS_CALL_DISKROM
	#define BIOS_CALL_DISKROM			BIOS_CALL_INTERSLOT
#endif

// MAIN-Bios module setting
#ifndef BIOS_USE_MAINROM
	#define BIOS_USE_MAINROM			TRUE	// Allow use of Main-ROM routines
#endif
#ifndef BIOS_USE_VDP
	#define BIOS_USE_VDP				TRUE	// Give access to Main-ROM routines related to VDP
#endif
#ifndef BIOS_USE_PSG
	#define BIOS_USE_PSG				TRUE	// Give access to Main-ROM routines related to PSG
#endif
#ifndef BIOS_USE_SUBROM
	#define BIOS_USE_SUBROM				TRUE	// Allow use of Sub-ROM routines (MSX2/2+/turbo R)
#endif
#ifndef BIOS_USE_DISKROM
	#define BIOS_USE_DISKROM			TRUE	// Allow use of Disk-ROM routines
#endif

//-----------------------------------------------------------------------------
// VDP MODULE
//-----------------------------------------------------------------------------

// VRAM addressing unit
// - VDP_VRAM_ADDR_14 ............. Use 14-bits 16K VRAM addressing for MSX1 (u16)
// - VDP_VRAM_ADDR_17 ............. Use 17-bits 128K VRAM addressing for MSX2/2+/turbo R (u32)

// VDP X/Y units
// - VDP_UNIT_U8 .................. X and Y use 8-bits values
// - VDP_UNIT_X16 ................. X use 16-bits and Y use 8-bits values
// - VDP_UNIT_Y16 ................. X use 8-bits and Y use 16-bits values
// - VDP_UNIT_U16 ................. X and Y use 16-bits values

// VDP screen modes (additionnal limitations come from the selected MSX_VERSION)
#ifndef VDP_USE_MODE_T1
	#define VDP_USE_MODE_T1				TRUE	// MSX1		Screen 0 Width 40
#endif
#ifndef VDP_USE_MODE_G1
	#define VDP_USE_MODE_G1				TRUE	// MSX1		Screen 1
#endif
#ifndef VDP_USE_MODE_G2
	#define VDP_USE_MODE_G2				TRUE	// MSX1		Screen 2
#endif
#ifndef VDP_USE_MODE_MC
	#define VDP_USE_MODE_MC				TRUE	// MSX1		Screen 3
#endif

#ifndef VDP_USE_VRAM16K
	#define VDP_USE_VRAM16K				TRUE	// Use 16K VRAM access functions on MSX2
#endif
#ifndef VDP_USE_SPRITE
	#define VDP_USE_SPRITE				TRUE	// Use sprite handling functions
#endif
#ifndef VDP_USE_COMMAND
	#define VDP_USE_COMMAND				TRUE	// Use VDP commands wrapper functions
#endif
#ifndef VDP_USE_CUSTOM_CMD
	#define VDP_USE_CUSTOM_CMD			FALSE	// Use custom VDP commands through data buffer
#endif
#ifndef VDP_AUTO_INIT
	#define VDP_AUTO_INIT				TRUE	// Call VDP_Initialize() at the first call to VDP_SetMode()
#endif
#ifndef VDP_USE_UNDOCUMENTED
	#define VDP_USE_UNDOCUMENTED		TRUE	// Allow the use of undocumented screen mode (WIP)
#endif
#ifndef VDP_USE_VALIDATOR
	#define VDP_USE_VALIDATOR			TRUE	// Handle some option specific for each VDP mode (highly recommended)
#endif
#ifndef VDP_USE_DEFAULT_PALETTE
	#define VDP_USE_DEFAULT_PALETTE		FALSE	// Add data for default MSX2 palette
#endif
#ifndef VDP_USE_MSX1_PALETTE
	#define VDP_USE_MSX1_PALETTE		FALSE	// Add data for default MSX1 palette
#endif
#ifndef VDP_USE_DEFAULT_SETTINGS
	#define VDP_USE_DEFAULT_SETTINGS	TRUE	// Auto-initialization of common VDP feature
#endif
#ifndef VDP_USE_16X16_SPRITE
	#define VDP_USE_16X16_SPRITE		TRUE	// Use 16x16 sprites mode
#endif
#ifndef VDP_USE_RESTORE_S0
	#define VDP_USE_RESTORE_S0			TRUE	// Do restore of status register pointer to S#0 (needed onlt for default BIOS ISR)
#endif

// ISR protection while modifiying VDP registers
// - VDP_ISR_SAFE_NONE ............ No ISR protection (for program not using VDP interruption)
// - VDP_ISR_SAFE_DEFAULT ......... Protect only VDP register pair writing (default behavior; ISR can read/write registers but VRAM ones)
// - VDP_ISR_SAFE_ALL ............. Protect all VDP writing process
#ifndef VDP_ISR_SAFE_MODE
	#define VDP_ISR_SAFE_MODE			VDP_ISR_SAFE_DEFAULT
#endif

//-----------------------------------------------------------------------------
// V9990  MODULE
//-----------------------------------------------------------------------------

// V9990 screen modes support
#ifndef V9_USE_MODE_P1
	#define V9_USE_MODE_P1				TRUE	// Tile mode 0 256x212
#endif
#ifndef V9_USE_MODE_P2
	#define V9_USE_MODE_P2				TRUE	// Tile mode 1 512x212
#endif
#ifndef V9_USE_MODE_B0
	#define V9_USE_MODE_B0				TRUE	// Bitmap mode 1 192x240 (Undocumented v9990 mode)
#endif
#ifndef V9_USE_MODE_B1
	#define V9_USE_MODE_B1				TRUE	// Bitmap mode 1 256x212
#endif
#ifndef V9_USE_MODE_B2
	#define V9_USE_MODE_B2				TRUE	// Bitmap mode 2 384x240
#endif
#ifndef V9_USE_MODE_B3
	#define V9_USE_MODE_B3				TRUE	// Bitmap mode 3 512x212
#endif
#ifndef V9_USE_MODE_B4
	#define V9_USE_MODE_B4				TRUE	// Bitmap mode 4 768x240
#endif
#ifndef V9_USE_MODE_B5
	#define V9_USE_MODE_B5				TRUE	// Bitmap mode 5 640x400 (VGA)
#endif
#ifndef V9_USE_MODE_B6
	#define V9_USE_MODE_B6				TRUE	// Bitmap mode 6 640x480 (VGA)
#endif
#ifndef V9_USE_MODE_B7
	#define V9_USE_MODE_B7				TRUE	// Bitmap mode 7 1024x212 (Undocumented v9990 mode)
#endif

#ifndef V9_INT_PROTECT
	#define V9_INT_PROTECT				TRUE	// VRAM access protection mode against interruption
#endif
// Palette input data format
// - V9_PALETTE_YSGBR_16 .......... 16 bits RGB + Ys [Ys|G|G|G|G|G|R|R] [R|R|R|B|B|B|B|B]
// - V9_PALETTE_GBR_16 ............ 16 bits RGB      [0|G|G|G|G|G|R|R] [R|R|R|B|B|B|B|B]
// - V9_PALETTE_RGB_24 ............ 24 bits RGB      [0|0|0|R|R|R|R|R] [0|0|0|G|G|G|G|G] [0|0|0|B|B|B|B|B]
#ifndef V9_PALETTE_MODE
	#define V9_PALETTE_MODE				V9_PALETTE_RGB_24
#endif

//-----------------------------------------------------------------------------
// INPUT MODULE
//-----------------------------------------------------------------------------

// Input module setting
#ifndef INPUT_USE_JOYSTICK
	#define INPUT_USE_JOYSTICK			TRUE	// Add functions to handle joystick using I/O port
#endif
#ifndef INPUT_USE_KEYBOARD
	#define INPUT_USE_KEYBOARD			TRUE	// Add functions to handle keyboard using I/O port
#endif
#ifndef INPUT_USE_MOUSE
	#define INPUT_USE_MOUSE				TRUE	// Add support for Mouse handling functions
#endif
#ifndef INPUT_USE_DETECT
	#define INPUT_USE_DETECT			TRUE	// Add feature to detect device plugged in General purpose ports
#endif
#ifndef INPUT_USE_ISR_PROTECTION
	#define INPUT_USE_ISR_PROTECTION	TRUE	// Disable interruptions while access PSG registers (needed if you use BIOS or access PSG in your own ISR)
#endif
#ifndef INPUT_JOY_UPDATE
	#define INPUT_JOY_UPDATE			FALSE	// Add function to update all joystick states at once
#endif
#ifndef INPUT_HOLD_SIGNAL
	#define INPUT_HOLD_SIGNAL			FALSE	// Determines whether functions that modify signals should keep the state of those they don't need to modify (which slows functions down a bit) 
#endif
#ifndef INPUT_KB_AS_JOYSTICK
	#define INPUT_KB_AS_JOYSTICK		TRUE	// Add function to read keyboard state as joystick input (see Keyboard_ReadAsJoystick)
#endif
// Key update handler
#ifndef INPUT_KB_UPDATE
	#define INPUT_KB_UPDATE				FALSE	// Add function to update all keyboard rows at once
#endif
#ifndef INPUT_KB_UPDATE_MIN
	#define INPUT_KB_UPDATE_MIN			0		// First row to update
#endif
#ifndef INPUT_KB_UPDATE_MAX
	#define INPUT_KB_UPDATE_MAX			8		// Last row to update (10 for numerical-pad, 8 otherwise)
#endif

//-----------------------------------------------------------------------------
// PADDLE MODULE
//-----------------------------------------------------------------------------

// Paddle module setting
#ifndef PADDLE_USE_CALIB
	#define PADDLE_USE_CALIB			TRUE	// Add functions paddle calibration feature
#endif

//-----------------------------------------------------------------------------
// MEMORY MODULE
//-----------------------------------------------------------------------------

#ifndef MEM_USE_VALIDATOR
	#define MEM_USE_VALIDATOR			FALSE	// Activate validator to handle invalide input value
#endif
#ifndef MEM_USE_FASTCOPY
	#define MEM_USE_FASTCOPY			FALSE	// Add support for fast-copy function (using unrolled-LDI loop)
#endif
#ifndef MEM_USE_FASTSET
	#define MEM_USE_FASTSET				FALSE	// Add support for fast-set function (using unrolled-LDI loop)
#endif
#ifndef MEM_USE_DYNAMIC
	#define MEM_USE_DYNAMIC				TRUE	// Add support for malloc style dynamic allocator
#endif
#ifndef MEM_USE_BUILTIN
	#define MEM_USE_BUILTIN				TRUE	// Use SDCC built-in memcpy and memset function instead of MSXgl ones
#endif

//-----------------------------------------------------------------------------
// MSX-DOS MODULE
//-----------------------------------------------------------------------------

#ifndef DOS_USE_FCB
	#define DOS_USE_FCB					TRUE	// Add support for file managment features through FCB structure
#endif
#ifndef DOS_USE_HANDLE
	#define DOS_USE_HANDLE				TRUE	// Add support for file managment features through file handle
#endif
#ifndef DOS_USE_UTILITIES
	#define DOS_USE_UTILITIES			TRUE	// Add support for file managment features through filename
#endif
#ifndef DOS_USE_VALIDATOR
	#define DOS_USE_VALIDATOR			TRUE	// Add support for last error backup and return value validation
#endif
#ifndef DOS_USE_ERROR_HANDLER
	#define DOS_USE_ERROR_HANDLER		TRUE	// Add support for MSX-DOS 1 error handler callback
#endif
#ifndef DOS_USE_BIOSCALL
	#define DOS_USE_BIOSCALL			TRUE	// Add support for call to BIOS routines
#endif

//-----------------------------------------------------------------------------
// CLOCK MODULE
//-----------------------------------------------------------------------------

#ifndef RTC_USE_CLOCK
	#define RTC_USE_CLOCK				TRUE	// Add functions to handle date and time
#endif
#ifndef RTC_USE_CLOCK_EXTRA
	#define RTC_USE_CLOCK_EXTRA			TRUE	// Add extra date and time functions that require additional data
#endif
#ifndef RTC_USE_SAVEDATA
	#define RTC_USE_SAVEDATA			TRUE	// Add functions to read/write into the CMOS 
#endif
#ifndef RTC_USE_SAVESIGNED
	#define RTC_USE_SAVESIGNED			TRUE	// Add signature handling to validate CMOS I/O
#endif

//-----------------------------------------------------------------------------
// DRAW MODULE
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// PRINT MODULE
//-----------------------------------------------------------------------------

// Print module setting
#ifndef PRINT_USE_TEXT
	#define PRINT_USE_TEXT				TRUE	// Allow use of Text font (T1-T2, G1-G3)
#endif
#ifndef PRINT_USE_2_PASS_FX
	#define PRINT_USE_2_PASS_FX			FALSE	// [Bitmap] Allow use 2-pass FX render to prevent character overlap
#endif
#ifndef PRINT_USE_GRAPH
	#define PRINT_USE_GRAPH				TRUE	// Allow use of character lines and boxes
#endif
#ifndef PRINT_USE_DRAW_STYLE
	#define PRINT_USE_DRAW_STYLE		FALSE	// Add line styles to the character lines and boxes (double, dashed, plain)
#endif
#ifndef PRINT_USE_FRAME
	#define PRINT_USE_FRAME				FALSE	// Add a text frame: the text is kept inside a window of the screen
#endif
#ifndef PRINT_USE_VALIDATOR
	#define PRINT_USE_VALIDATOR			TRUE	// Add validator character code
#endif
#ifndef PRINT_USE_UNIT
	#define PRINT_USE_UNIT				FALSE	// Display integer type (h: hexadecimal, b: binary)
#endif
#ifndef PRINT_USE_FORMAT
	#define PRINT_USE_FORMAT			TRUE	// Add printf type function
#endif
#ifndef PRINT_USE_32B
	#define PRINT_USE_32B				TRUE	// Allow to print 32-bits integers
#endif
#ifndef PRINT_USE_MULTIFONT
	#define PRINT_USE_MULTIFONT			FALSE	// Use multiple fonts (each one with its own data structure)
#endif
// Character width
// - PRINT_WIDTH_1 (text mode)
// - PRINT_WIDTH_6
// - PRINT_WIDTH_8
// - PRINT_WIDTH_X (variable)
// Character height
// - PRINT_HEIGHT_1 (text mode)
// - PRINT_HEIGHT_8
// - PRINT_HEIGHT_X (variable)

//-----------------------------------------------------------------------------
// SPRITE FX MODULE
//-----------------------------------------------------------------------------

// Supported sprite size
#define SPRITEFX_USE_8x8			TRUE	// Use 8x8 pixels effects
#define SPRITEFX_USE_16x16			TRUE	// Use 16x16 pixels effects

// Supported effect
#ifndef SPRITEFX_USE_CROP
	#define SPRITEFX_USE_CROP			TRUE	// Use cropping effect
#endif
#ifndef SPRITEFX_USE_FLIP
	#define SPRITEFX_USE_FLIP			TRUE	// Use flipping effect
#endif
#ifndef SPRITEFX_USE_MASK
	#define SPRITEFX_USE_MASK			TRUE	// Use masking effect
#endif
#ifndef SPRITEFX_USE_ROTATE
	#define SPRITEFX_USE_ROTATE			TRUE	// Use rotating effect
#endif

//-----------------------------------------------------------------------------
// GAME MAIN MODULE
//-----------------------------------------------------------------------------

// Game state setting
#ifndef GAME_USE_STATE
	#define GAME_USE_STATE				TRUE	// Add state machine features
#endif
#ifndef GAME_USE_VSYNC
	#define GAME_USE_VSYNC				TRUE	// Add vertical synchronization features
#endif
#ifndef GAME_USE_LOOP
	#define GAME_USE_LOOP				TRUE	// Add game main loop with call to v-synch and state
#endif
#ifndef GAME_USE_SYNC_50HZ
	#define GAME_USE_SYNC_50HZ			TRUE	// Force 50Hz synchronization on 60Hz machine
#endif

//-----------------------------------------------------------------------------
// GAME PAWN MODULE
//-----------------------------------------------------------------------------

// Pawn setting
#ifndef PAWN_ID_PER_LAYER
	#define PAWN_ID_PER_LAYER			FALSE	// Set sprite ID for each layer (otherwise set per pawn)
#endif
#ifndef PAWN_USE_RT_LOAD
	#define PAWN_USE_RT_LOAD			FALSE	// Load sprite pattern data on the fly (real-time)
#endif
#ifndef PAWN_USE_SPRT_FX
	#define PAWN_USE_SPRT_FX			FALSE	// Allow sprite effects (crop, flip, mask, rotate)
#endif
#ifndef PAWN_USE_DEFAULT_ACTION
	#define PAWN_USE_DEFAULT_ACTION		FALSE	// Add a callback to choose the action that follows a not looping one (action 0 otherwise)
#endif
#ifndef PAWN_SPRITE_SIZE
	#define PAWN_SPRITE_SIZE			16		// Sprite size mode (8 for 8x8 pixel mode, or 16 for 16x16)
#endif
#ifndef PAWN_BLEND_OFFSET
	#define PAWN_BLEND_OFFSET			12		// Sprite pattern offset for blending mode
#endif
#ifndef PAWN_USE_PHYSICS
	#define PAWN_USE_PHYSICS			TRUE	// Add physics and collision features
#endif
// Pawn coordinate unit
// - PAWN_UNIT_SCREEN				Default screen (pixel) unit (8-bit unsigned int)
// - PAWN_UNIT_QMN(n)				Fixed-point (Qm.n) unit (16-bit signed int)
#ifndef PAWN_UNIT
	#define PAWN_UNIT					PAWN_UNIT_SCREEN
#endif
// Pawn's bound (can be fixed for all pawn, or setable for each one)
#ifndef PAWN_BOUND_X
	#define PAWN_BOUND_X				PAWN_BOUND_CUSTOM
#endif
#ifndef PAWN_BOUND_Y
	#define PAWN_BOUND_Y				PAWN_BOUND_CUSTOM
#endif
// Collision position options for each pawn's side
// - PAWN_COL_0
// - PAWN_COL_25
// - PAWN_COL_50
// - PAWN_COL_75
// - PAWN_COL_100
#ifndef PAWN_COL_DOWN
	#define PAWN_COL_DOWN				(PAWN_COL_25|PAWN_COL_75)
#endif
#ifndef PAWN_COL_UP
	#define PAWN_COL_UP					PAWN_COL_50
#endif
#ifndef PAWN_COL_RIGHT
	#define PAWN_COL_RIGHT				PAWN_COL_50
#endif
#ifndef PAWN_COL_LEFT
	#define PAWN_COL_LEFT				PAWN_COL_50
#endif
// Options to determine which border collide or trigger events
// - PAWN_BORDER_NONE
// - PAWN_BORDER_DOWN
// - PAWN_BORDER_UP
// - PAWN_BORDER_RIGHT
// - PAWN_BORDER_LEFT
// Top/bottom border position (in pixel)
#ifndef PAWN_BORDER_MIN_Y
	#define PAWN_BORDER_MIN_Y			0		// High border Y coordinade
#endif
#ifndef PAWN_TILEMAP_WIDTH
	#define PAWN_TILEMAP_WIDTH			32		// Width of the tiles map
#endif
// Collision tilemap source
// - PAWN_TILEMAP_SRC_AUTO ........ Backward compatibility option
// - PAWN_TILEMAP_SRC_RAM ......... Tilemap located in a buffer in RAM (best for performance)
// - PAWN_TILEMAP_SRC_VRAM ........ Tilemap located in VRAM (slow but don't need additionnal data)
// - PAWN_TILEMAP_SRC_V9 .......... Tilemap located in V9990's VRAM
// Pawn's sprite mode
// - PAWN_SPT_MODE_AUTO ........... Backward compatibility option
// - PAWN_SPT_MODE_MSX1 ........... Sprite Mode 1 (MSX1 screens)
// - PAWN_SPT_MODE_MSX2 ........... Sprite Mode 2 unicolor (MSX2 screens)
// - PAWN_SPT_MODE_MSX2_MULTI ..... Sprite Mode 2 multi-color (MSX2 screens)
// - PAWN_SPT_MODE_MSX12 .......... Sprite Mode 1 & 2 unicolor (MSX1 & MSX2 screens)
// - PAWN_SPT_MODE_V9_P1 .......... V9990 sprite in P1 mode
// - PAWN_SPT_MODE_V9_P2 .......... V9990 sprite in P2 mode

//-----------------------------------------------------------------------------
// GAME MENU MODULE
//-----------------------------------------------------------------------------

#ifndef MENU_USE_DEFAULT_CALLBACK
	#define MENU_USE_DEFAULT_CALLBACK	TRUE	// Use default input/print callback
#endif
#ifndef MENU_SCREEN_WIDTH
	#define MENU_SCREEN_WIDTH			MENU_VARIABLE		// Screen width
#endif
#ifndef MENU_FRAME_Y
	#define MENU_FRAME_Y				6		// Frame position Y
#endif
#ifndef MENU_FRAME_HEIGHT
	#define MENU_FRAME_HEIGHT			8		// Frame height
#endif
#ifndef MENU_CHAR_CLEAR
	#define MENU_CHAR_CLEAR				'\0'	// Clear character
#endif
#ifndef MENU_CHAR_CURSOR
	#define MENU_CHAR_CURSOR			'@'		// Cursor character
#endif
#ifndef MENU_CHAR_TRUE
	#define MENU_CHAR_TRUE				'O'		// True character
#endif
#ifndef MENU_CHAR_FALSE
	#define MENU_CHAR_FALSE				'X'		// False character
#endif
#ifndef MENU_CHAR_LEFT
	#define MENU_CHAR_LEFT				'<'		// Left edit character
#endif
#ifndef MENU_CHAR_RIGHT
	#define MENU_CHAR_RIGHT				'>'		// Right edit character
#endif
#ifndef MENU_TITLE_X
	#define MENU_TITLE_X				4		// Title position X
#endif
#ifndef MENU_TITLE_Y
	#define MENU_TITLE_Y				6		// Title position Y
#endif
#ifndef MENU_ITEM_X
	#define MENU_ITEM_X					6		// Item label X position
#endif
#ifndef MENU_ITEM_Y
	#define MENU_ITEM_Y					8		// Item label X position
#endif
#ifndef MENU_ITEM_X_GOTO
	#define MENU_ITEM_X_GOTO			6		// Goto type item label X position
#endif
#ifndef MENU_ITEM_ALIGN
	#define MENU_ITEM_ALIGN				MENU_ITEM_ALIGN_LEFT // Item label alignment
#endif
#ifndef MENU_ITEM_ALIGN_GOTO
	#define MENU_ITEM_ALIGN_GOTO		MENU_ITEM_ALIGN_LEFT // Goto type item label alignment
#endif
// Type of cursor
// - MENU_CURSOR_MODE_NONE ........ No cursor
// - MENU_CURSOR_MODE_CHAR ........ Character cursor
// - MENU_CURSOR_MODE_SPRT ........ Sprite cursor
#ifndef MENU_CURSOR_MODE
	#define MENU_CURSOR_MODE			MENU_CURSOR_MODE_CHAR
#endif
#ifndef MENU_CURSOR_OFFSET
	#define MENU_CURSOR_OFFSET			(-2)	// Cursor X position offset
#endif

//-----------------------------------------------------------------------------
// GAME QUEST VARIABLES MODULE
//-----------------------------------------------------------------------------

#ifndef BITFIELD_MAX
	#define BITFIELD_MAX				64	// Maximum number of quest variables (8 variables per byte)
#endif

//-----------------------------------------------------------------------------
// STRING MODULE
//-----------------------------------------------------------------------------

// Support for integer to ASCII string converter functions
#ifndef STRING_USE_FROM_INT8
	#define STRING_USE_FROM_INT8		TRUE	// Signed 8-bits integer to string
#endif
#ifndef STRING_USE_FROM_UINT8
	#define STRING_USE_FROM_UINT8		TRUE	// Unsigned 8-bits integer to string
#endif
#ifndef STRING_USE_FROM_INT16
	#define STRING_USE_FROM_INT16		TRUE	// Signed 16-bits integer to string
#endif
#ifndef STRING_USE_FROM_UINT16
	#define STRING_USE_FROM_UINT16		TRUE	// Unsigned 16-bits integer to string
#endif

// Support for sprintf style formating function
#ifndef STRING_USE_FORMAT
	#define STRING_USE_FORMAT			TRUE
#endif
#ifndef STRING_USE_INT32
	#define STRING_USE_INT32			TRUE	// Add support for 32-bits integer
#endif

//-----------------------------------------------------------------------------
// KANJI MODULE
//-----------------------------------------------------------------------------

#ifndef KANJI_USE_DETECT
	#define KANJI_USE_DETECT			TRUE	// Add feature to detect the supported kanji level
#endif
#ifndef KANJI_USE_LEVEL2
	#define KANJI_USE_LEVEL2			TRUE	// Add feature to handle kanji level 2
#endif

//-----------------------------------------------------------------------------
// SCROLL MODULE
//-----------------------------------------------------------------------------

// Allow horizontal and/or vertical scrolling
#ifndef SCROLL_HORIZONTAL
	#define SCROLL_HORIZONTAL			TRUE	// Activate horizontal scrolling
#endif
#ifndef SCROLL_VERTICAL
	#define SCROLL_VERTICAL				TRUE	// Activate vertical scrolling
#endif
// Source data info
#ifndef SCROLL_SRC_X
	#define SCROLL_SRC_X				64		// Start X coordinate of the source data
#endif
#ifndef SCROLL_SRC_Y
	#define SCROLL_SRC_Y				0		// Start Y coordinate of the source data
#endif
#ifndef SCROLL_SRC_W
	#define SCROLL_SRC_W				128		// Width of the source data
#endif
#ifndef SCROLL_SRC_H
	#define SCROLL_SRC_H				24		// Height of the source data
#endif
// Destination data info
#ifndef SCROLL_DST_X
	#define SCROLL_DST_X				0		// Destination x coordinate (in layout table)
#endif
#ifndef SCROLL_DST_Y
	#define SCROLL_DST_Y				2		// Destination y coordinate (in layout table)
#endif
#ifndef SCROLL_DST_W
	#define SCROLL_DST_W				32		// Destination width
#endif
#ifndef SCROLL_DST_H
	#define SCROLL_DST_H				20		// Destination height
#endif
#ifndef SCROLL_SCREEN_W
	#define SCROLL_SCREEN_W				32		// Screen width in tile number
#endif
// Allow scroll data looping (only for horizontal scrolling)
#ifndef SCROLL_WRAP
	#define SCROLL_WRAP					TRUE
#endif
// Use screen position adjust register (allow per-pixel scrolling) [MSX2]
// Use sprite mask (allow smooth per-pixel scrolling) [MSX2]
#ifndef SCROLL_MASK_ID
	#define SCROLL_MASK_ID				0		// First sprite ID to use
#endif
#ifndef SCROLL_MASK_COLOR
	#define SCROLL_MASK_COLOR			COLOR_BLACK // Must be the same than border color
#endif
#ifndef SCROLL_MASK_PATTERN
	#define SCROLL_MASK_PATTERN			0		// Sprite pattern to use
#endif

//-----------------------------------------------------------------------------
// TILE
//-----------------------------------------------------------------------------

#ifndef TILE_WIDTH
	#define TILE_WIDTH					8		// Tile width
#endif
#ifndef TILE_HEIGHT
	#define TILE_HEIGHT					8		// Tile height
#endif
#ifndef TILE_BPP
	#define TILE_BPP					4		// Screen bits-per-pixel
#endif
#ifndef TILE_SCREEN_WIDTH
	#define TILE_SCREEN_WIDTH			256		// Screen width
#endif
#ifndef TILE_SCREEN_HEIGHT
	#define TILE_SCREEN_HEIGHT			212		// Screen height
#endif
#ifndef TILE_USE_SKIP
	#define TILE_USE_SKIP				TRUE	// Skip drawing of a given index
#endif
#ifndef TILE_SKIP_INDEX
	#define TILE_SKIP_INDEX				0		// The index tile to skip
#endif

//-----------------------------------------------------------------------------
// AUDIO
//-----------------------------------------------------------------------------

// PSG options
// - PSG_INTERNAL ................. Use internal PSG chip (port A0-A2)
// - PSG_EXTERNAL ................. Use external PSG chip (port 10-12)
// - PSG_BOTH ..................... Use both internal and external PSG chips
// - PSG_DARKY .................... Use the two PSG chips of the Darky cartridge (port 44-46 and 4C-4E)
// - PSG_OPNA ..................... Use the PSG part of the YM2608 chip (Makoto cartridge, port 14-15)
// The chips can be added, up to 5 PSG: PSG_BOTH+PSG_DARKY+PSG_OPNA. Their order is always the one above
#ifndef PSG_CHIP
	#define PSG_CHIP					PSG_INTERNAL
#endif
// - PSG_DIRECT ................... Function set directly the PSG registers
// - PSG_INDIRECT ................. Function set a buffer (Apply() function must be call once a frame)
#ifndef PSG_ACCESS
	#define PSG_ACCESS					PSG_INDIRECT
#endif
#ifndef PSG_USE_NOTES
	#define PSG_USE_NOTES				FALSE	// Add notes table to convert note to tone
#endif
#ifndef PSG_USE_EXTRA
	#define PSG_USE_EXTRA				TRUE	// Add helper functions to handle PSG settings
#endif
#ifndef PSG_USE_RESUME
	#define PSG_USE_RESUME				TRUE	// Add function to allow playback pause and resume
#endif
#ifndef PSG_USE_DETECTION
	#define PSG_USE_DETECTION			FALSE	// Add functions to detect the PSG chips
#endif
#ifndef PSG_USE_CHANNEL
	#define PSG_USE_CHANNEL				FALSE	// Add functions to get the state of the channels
#endif

// MSX-Music options
#ifndef MSXAUDIO_USE_RESUME
	#define MSXAUDIO_USE_RESUME			TRUE	// Add function to allow playback pause and resume
#endif
#ifndef MSXAUDIO_USE_CHANNEL
	#define MSXAUDIO_USE_CHANNEL		FALSE	// Add functions to get the state of the channels
#endif
#ifndef MSXAUDIO_USE_ADPCM
	#define MSXAUDIO_USE_ADPCM			FALSE	// Add function to load ADPCM samples
#endif

// MSX-Audio options
#ifndef MSXMUSIC_USE_RESUME
	#define MSXMUSIC_USE_RESUME			TRUE	// Add function to allow playback pause and resume
#endif
#ifndef MSXMUSIC_USE_CHANNEL
	#define MSXMUSIC_USE_CHANNEL		FALSE	// Add functions to get the state of the channels
#endif

// SCC options
#ifndef SCC_USE_EXTA
	#define SCC_USE_EXTA				TRUE	// Add helper functions to handle PSG settings
#endif
#ifndef SCC_USE_RESUME
	#define SCC_USE_RESUME				TRUE	// Add function to allow playback pause and resume
#endif
#ifndef SCC_USE_CHANNEL
	#define SCC_USE_CHANNEL				FALSE	// Add functions to get the state of the channels
#endif
// - SCC_SLOT_DIRECT .............. Program on a SCC cartridge
// - SCC_SLOT_FIXED	............... Fixed slot-id (non-expanded second cartridge slot)
// - SCC_SLOT_USER ................ Defined by the user
// - SCC_SLOT_AUTO ................ First auto-detected cartridge
#ifndef SCC_SLOT_MODE
	#define SCC_SLOT_MODE				SCC_SLOT_AUTO
#endif

// OPL4 (YMF278, Moonsound) options
#ifndef OPL4_USE_WAVE
	#define OPL4_USE_WAVE				TRUE	// Add functions to handle the wave memory
#endif
#ifndef OPL4_USE_RESUME
	#define OPL4_USE_RESUME				TRUE	// Add function to allow playback pause and resume
#endif
#ifndef OPL4_USE_CHANNEL
	#define OPL4_USE_CHANNEL			FALSE	// Add functions to get the state of the channels
#endif

// OPNA (YM2608, Makoto) options
#ifndef OPNA_USE_ADPCM
	#define OPNA_USE_ADPCM				TRUE	// Add functions to load and play ADPCM samples
#endif
#ifndef OPNA_USE_RESUME
	#define OPNA_USE_RESUME				TRUE	// Add function to allow playback pause and resume
#endif
#ifndef OPNA_USE_CHANNEL
	#define OPNA_USE_CHANNEL			FALSE	// Add functions to get the state of the channels
#endif

// VGM supported chip
#ifndef VGM_USE_PSG
	#define VGM_USE_PSG					TRUE	// Allow PSG data parsing and audio output
#endif
#ifndef VGM_USE_MSXMUSIC
	#define VGM_USE_MSXMUSIC			TRUE	// Allow MSX-Music data parsing and audio output
#endif
#ifndef VGM_USE_MSXAUDIO
	#define VGM_USE_MSXAUDIO			TRUE	// Allow MSX-Audio data parsing and audio output
#endif
#ifndef VGM_USE_SCC
	#define VGM_USE_SCC					TRUE	// Allow SCC data parsing and audio output
#endif
#ifndef VGM_USE_OPL4
	#define VGM_USE_OPL4				FALSE	// Allow OPL4, OPL3 and OPL2 data parsing and audio output (on OPL4)
#endif
#ifndef VGM_USE_OPNA
	#define VGM_USE_OPNA				FALSE	// Allow OPNA and OPN data parsing and audio output (on OPNA)
#endif

// PCM-Encoder supported frequency (more than 1 value allowed)
// - PCMENC_NONE, PCMENC_8K, PCMENC_11K, PCMENC_22K and PCMENC_44K
#ifndef PCMENC_FREQ
	#define PCMENC_FREQ					PCMENC_8K | PCMENC_11K | PCMENC_22K | PCMENC_44K
#endif

// PCMPlay
// - PCMPLAY_8K or PCMPLAY_11K
#ifndef PCMPLAY_FREQ
	#define PCMPLAY_FREQ				PCMPLAY_8K
#endif
#ifndef PCMPLAY_USE_RESTORE
	#define PCMPLAY_USE_RESTORE			FALSE
#endif

// PT3 options
#ifndef PT3_SKIP_HEADER
	#define PT3_SKIP_HEADER				TRUE	// Don't use PT3 data header (first 100 bytes must be truncated)
#endif
#ifndef PT3_AUTOPLAY
	#define PT3_AUTOPLAY				TRUE	// Play music automatically
#endif
#ifndef PT3_EXTRA
	#define PT3_EXTRA					TRUE	// Add helper functions
#endif

// ayFX options
// - AYFX_BUFFER_DEFAULT .......... Use PSG module's PSG registers buffer
// - AYFX_BUFFER_PSG2 ............. Use PSG module's 2nd PSG registers buffer (only if PSG_CHIP has at least 2 chips)
// - AYFX_BUFFER_PT3 .............. Use PT3 module's PSG registers buffer
#ifndef AYFX_BUFFER
	#define AYFX_BUFFER					AYFX_BUFFER_PT3
#endif

// TriloTracker options
#ifndef TRILO_USE_SFXPLAY
	#define TRILO_USE_SFXPLAY			TRUE	// Add SFX playback through Trilo SCC player (ayFX + SCC format)
#endif
#ifndef TRILO_USE_TREMOLO
	#define TRILO_USE_TREMOLO			TRUE	// Add support for tremolo effect (little bit expensive)
#endif
#ifndef TRILO_USE_TAIL
	#define TRILO_USE_TAIL				FALSE	// Add tail to prevent volume to fall to zero
#endif

// LVGM replayer options
#ifndef LVGM_USE_PSG
	#define LVGM_USE_PSG				TRUE	// Add parser for PSG data
#endif
#ifndef LVGM_USE_MSXMUSIC
	#define LVGM_USE_MSXMUSIC			TRUE	// Add parser for MSX-Music data
#endif
#ifndef LVGM_USE_MSXAUDIO
	#define LVGM_USE_MSXAUDIO			TRUE	// Add parser for MSX-Audio data
#endif
#ifndef LVGM_USE_SCC
	#define LVGM_USE_SCC				TRUE	// Add parser for Konami SCC data
#endif
#ifndef LVGM_USE_SCCI
	#define LVGM_USE_SCCI				FALSE	// Add parser for Konami SCC+ data
#endif
#ifndef LVGM_USE_PSG2
	#define LVGM_USE_PSG2				FALSE	// Add parser for secondary PSG data (need at least 2 chips in PSG_CHIP)
#endif
#ifndef LVGM_USE_OPL4
	#define LVGM_USE_OPL4				FALSE	// Add parser for OPL4 data
#endif
#ifndef LVGM_USE_OPNA
	#define LVGM_USE_OPNA				FALSE	// Add parser for OPNA data
#endif
#ifndef LVGM_USE_NOTIFY
	#define LVGM_USE_NOTIFY				TRUE	// Add notification callback
#endif
#ifndef LVGM_USE_REPLAY
	#define LVGM_USE_REPLAY				TRUE	// Add support for the "replay" compression
#endif

// WYZ Tracker replayer options
// Channels number
// - WYZ_3CH
// - WYZ_6CH
#ifndef WYZ_CHANNELS
	#define WYZ_CHANNELS				WYZ_3CH	// Number of supported channels (can be 3 for 1 PSG or 6 for 2 PSG)
#endif
#ifndef WYZ_USE_DIRECT_ACCESS
	#define WYZ_USE_DIRECT_ACCESS		FALSE	// Send data directly to PSG registers (otherwise, write in a RAM buffer)
#endif
#ifndef WYZ_CHAN_BUFFER_SIZE
	#define WYZ_CHAN_BUFFER_SIZE		0x20	// Size of the channel buffer
#endif

// Arkos Tracker options
#ifndef ARKOS_ISR_PROTECTION
	#define ARKOS_ISR_PROTECTION		TRUE	// Prevent interruption during audio update
#endif
#ifndef AKY_USE_SFX
	#define AKY_USE_SFX					FALSE	// Add sound effects to the AKY replayers
#endif
#ifndef ARKOS_SFX_START_IDX
	#define ARKOS_SFX_START_IDX			0		// Do SFX indexes start at 0 or 1? Default is 0 but Arkos Tracker use 1
#endif
#ifndef ARKOS_USE_EVENT
	#define ARKOS_USE_EVENT				TRUE	// Support for event callback function (AKG replayer only)
#endif

// NDP player options
#ifndef NDP_USE_INDERCT
	#define NDP_USE_INDERCT				FALSE	// Output music data into RAM buffer (need to use with ayFX for example)
#endif

//-----------------------------------------------------------------------------
// MATH MODULE
//-----------------------------------------------------------------------------

// Random methods
// - RANDOM_8_NONE ................ No 8-bits random
// - RANDOM_8_REGISTER ............ R Register value (7-bits)
// - RANDOM_8_RACC ................ R Register accumulation (7-bits)
// - RANDOM_8_ION ................. Ion Random
// - RANDOM_8_MEMORY .............. Memory Peek from R
#ifndef RANDOM_8_METHOD
	#define RANDOM_8_METHOD				RANDOM_8_ION
#endif
// - RANDOM_16_NONE ............... No 16-bits random
// - RANDOM_16_LINEAR ............. Linear congruential
// - RANDOM_16_XORSHIFT ........... XOR Shift
// - RANDOM_16_LFSR_LCG ........... Combined LFSR/LCG
#ifndef RANDOM_16_METHOD
	#define RANDOM_16_METHOD			RANDOM_16_XORSHIFT
#endif

//-----------------------------------------------------------------------------
// COMPRESS
//-----------------------------------------------------------------------------

// RLEp compression
#ifndef COMPRESS_USE_RLEP
	#define COMPRESS_USE_RLEP			TRUE	// Use RLEp unpacker
#endif
#ifndef COMPRESS_USE_RLEP_DEFAULT
	#define COMPRESS_USE_RLEP_DEFAULT	TRUE	// Data include the default value (0 otherwise)
#endif
#ifndef COMPRESS_USE_RLEP_FIXSIZE
	#define COMPRESS_USE_RLEP_FIXSIZE	FALSE	// Gize the data size as function input (loop up to terminator otherwise)
#endif

#ifndef COMPRESS_USE_RLEP_MASK
	#define COMPRESS_USE_RLEP_MASK		FALSE	// Type 2 chunks are 6 bytes from 2 values (MSXzip 1.6), instead of 2 repeated bytes
#endif

// Unpack to VRAM
// Address given to the *_UnpackToVRAM functions
// - VDP_VRAM_ADDR_14 ............. 14-bit address: first 16 KB (u16 dest)
// - VDP_VRAM_ADDR_17 ............. 17-bit address: 128 KB, not on MSX1 (u16 destLow, u8 destHigh)
#ifndef COMPRESS_VRAM_ADDR
	#define COMPRESS_VRAM_ADDR			VDP_VRAM_ADDR_14
#endif
// Disable interruption mode (Pletter and Bitbuster to the first 16 KB have their own options)
// - COMPRESS_DI_NONE ............. Don't disable interruption
// - COMPRESS_DI_FULL ............. Disable interruption during the whole function
// - COMPRESS_DI_LOOP ............. Disable interruption while the VRAM address is set
#ifndef COMPRESS_DI_MODE
	#define COMPRESS_DI_MODE			COMPRESS_DI_LOOP
#endif
// VRAM access timing mode (same remark)
// - COMPRESS_WRITE_SAFE .......... Safe VRAM access speed (29 t-states)
// - COMPRESS_WRITE_QUICK ......... No wait, for a disabled display
#ifndef COMPRESS_WRITE_MODE
	#define COMPRESS_WRITE_MODE			COMPRESS_WRITE_SAFE
#endif

// Pletter compression
#ifndef PLETTER_LENGTHINDATA
	#define PLETTER_LENGTHINDATA		FALSE	// Is length included in data (first 2 bytes)
#endif
// Disable interruption mode
// - PLETTER_DI_NONE .............. Don't disable interruption
// - PLETTER_DI_FULL .............. Disable interruption during the whole function
// - PLETTER_DI_LOOP .............. Disable interruption during VRAM write loop
#ifndef PLETTER_DI_MODE
	#define PLETTER_DI_MODE				PLETTER_DI_LOOP
#endif
// VRAM write timing mode
// - PLETTER_WRITE_SAFE ........... Safe VRAM write speed (30 t-states)
// - PLETTER_WRITE_NODISPLAY ...... Safe VRAM write speed when screen display disable (22 t-states)
// - PLETTER_WRITE_MINIMAL ........ Minimal wait beetween write (17 t-states)
// - PLETTER_WRITE_QUICK .......... No wait beetween write (12 t-states)
// - PLETTER_WRITE_AUTO ........... Determine the worst case according to selected screen mode (12~30 t-states)
#ifndef PLETTER_WRITE_MODE
	#define PLETTER_WRITE_MODE			PLETTER_WRITE_SAFE
#endif

// BitBuster compression
// VRAM write timing mode
// - BITBUSTER_WRITE_SAFE ......... Safe VRAM write speed (include nop between write)
// - BITBUSTER_WRITE_QUICK ........ No wait beetween write
#ifndef BITBUSTER_WRITE_MODE
	#define BITBUSTER_WRITE_MODE		BITBUSTER_WRITE_SAFE
#endif

// ZX0 compression
// Unpack mode
// - ZX0_MODE_STANDARD ............ Standard routine: 68 bytes only
// - ZX0_MODE_TURBO ............... Turbo routine: 126 bytes, about 21% faster
// - ZX0_MODE_FAST ................ Fast routine: 187 bytes, about 25% faster
// - ZX0_MODE_MEGA ................ Mega routine: 673 bytes, about 28% faster
#ifndef ZX0_MODE
	#define ZX0_MODE					ZX0_MODE_STANDARD
#endif

// LZ48 compression
// - LZ48_MODE_STANDARD ........... Standard routine
// - LZ48_MODE_SPEED .............. Version optimized for speed
// - LZ48_MODE_SIZE ............... Version optimized for size
#ifndef LZ48_MODE
	#define LZ48_MODE					LZ48_MODE_STANDARD
#endif

// MSXi compressor support
#define MSXi_USE_COMP_NONE			TRUE
#define MSXi_USE_COMP_CROP16		TRUE
#define MSXi_USE_COMP_CROP32		TRUE
#define MSXi_USE_COMP_CROP256		TRUE
#define MSXi_USE_COMP_CROPLINE16	TRUE
#define MSXi_USE_COMP_CROPLINE32	TRUE
#define MSXi_USE_COMP_CROPLINE256	TRUE
#define MSXi_USE_COMP_RLE0			TRUE
#define MSXi_USE_COMP_RLE4			TRUE
#define MSXi_USE_COMP_RLE8			TRUE

//-----------------------------------------------------------------------------
// NINJATAP MODULE
//-----------------------------------------------------------------------------

// Supported driver(s)
// - NTAP_DRIVER_MSXGL ............ MSXgl custom driver (based on DM-System2 one)
// - NTAP_DRIVER_GIGAMIX .......... Original Gigamix's DM-System2 driver
// - NTAP_DRIVER_SHINOBI .......... Shinobi Tap driver by Danjovic
#ifndef NTAP_DRIVER
	#define NTAP_DRIVER					NTAP_DRIVER_MSXGL | NTAP_DRIVER_GIGAMIX | NTAP_DRIVER_SHINOBI
#endif
#ifndef NTAP_USE_PREVIOUS
	#define NTAP_USE_PREVIOUS			TRUE	// Backup previous data to allow push/release detection
#endif

//-----------------------------------------------------------------------------
// LIGHT GUN MODULE
//-----------------------------------------------------------------------------

// Supported light guns (can be cumulated)
// - LIGHTGUN_ASCII ............... ASCII Plus-X Terminator Laser
// - LIGHTGUN_GUNSTICK ............ MHT Ingenieros Gun-Stick
// - LIGHTGUN_PHENIX .............. Phenix Light Gun
#ifndef LIGHTGUN_DRIVER
	#define LIGHTGUN_DRIVER				(LIGHTGUN_ASCII + LIGHTGUN_GUNSTICK + LIGHTGUN_PHENIX)
#endif
// Phenix Light Gun options
#ifndef LIGHTGUN_USE_UPDATE
	#define LIGHTGUN_USE_UPDATE			TRUE	// Detect the hits frame by frame (LightGun_Phenix_Update)
#endif
#ifndef LIGHTGUN_USE_CALIBRATE
	#define LIGHTGUN_USE_CALIBRATE		TRUE	// Add function to measure the latency of the display
#endif
#ifndef LIGHTGUN_FRAME_DURATION
	#define LIGHTGUN_FRAME_DURATION		2		// Default number of frames of each detection phase (black, white, black)
#endif
#ifndef LIGHTGUN_FRAME_LATENCY
	#define LIGHTGUN_FRAME_LATENCY		4		// Default number of frames given to the display to show them
#endif

//-----------------------------------------------------------------------------
// PAC MODULE
//-----------------------------------------------------------------------------

#ifndef PAC_USE_SIGNATURE
	#define PAC_USE_SIGNATURE			TRUE	// Handle application signature to validate saved data
#endif
#ifndef PAC_USE_VALIDATOR
	#define PAC_USE_VALIDATOR			TRUE	// Add code to validate input parameters 
#endif
#ifndef PAC_DEVICE_MAX
	#define PAC_DEVICE_MAX				4		// Maximum number of supported PAC devices
#endif
// SRAM access method
// - PAC_ACCESS_DIRECT ............ Direct access to SRAM (must be selected in page 1)
// - PAC_ACCESS_BIOS .............. Access through BIOS routines
// - PAC_ACCESS_SWITCH_BIOS ....... Access through BIOS routines with BIOS switched in
// - PAC_ACCESS_SYSTEM ............ Access through MSXgl routine (no need BIOS)
#ifndef PAC_ACCESS
	#define PAC_ACCESS					PAC_ACCESS_BIOS
#endif

//-----------------------------------------------------------------------------
// QR CODE MODULE
//-----------------------------------------------------------------------------

#ifndef QRCODE_VERSION_MIN
	#define QRCODE_VERSION_MIN			1		// The minimum version number supported in the QR Code Model 2 standard
#endif
#ifndef QRCODE_VERSION_MAX
	#define QRCODE_VERSION_MAX			20		// The maximum version number supported in the QR Code Model 2 standard
#endif
#ifndef QRCODE_VERSION_CUSTOM
	#define QRCODE_VERSION_CUSTOM		FALSE	// TRUE: Allow to define version using <QRCode_SetVersion>. FALSE: Use hardcoded min/max version
#endif
#ifndef QRCODE_USE_BYTE_ONLY
	#define QRCODE_USE_BYTE_ONLY		TRUE	// TRUE: Allow only BYTE mode. FALSE allow all mode including NUMERIC, ALPHANUMERIC, KANJI and ECI.
#endif
#ifndef QRCODE_USE_EXTRA
	#define QRCODE_USE_EXTRA			FALSE	// TRUE: Add extra function to generate custom data segments.
#endif
#ifndef QRCODE_BOOST_ECL
	#define QRCODE_BOOST_ECL			FALSE	// If boostEcl is TRUE, then the ECC level of the result may be higher than the ecl argument if it can be done without increasing the version. QRCODE_PARAM_CUSTOM: Allow to use <QRCode_SetBoostECL> function.
#endif

#ifndef QRCODE_TINY_VERSION
	#define QRCODE_TINY_VERSION			10		// The version number supported in the QR Code Model 2 standard
#endif
// Error correction level
// - QRCODE_ECC_LOW ............... The QR Code can tolerate about  7% erroneous codewords
// - QRCODE_ECC_MEDIUM ............ The QR Code can tolerate about 15% erroneous codewords
// - QRCODE_ECC_QUARTILE .......... The QR Code can tolerate about 25% erroneous codewords
// - QRCODE_ECC_HIGH .............. The QR Code can tolerate about 30% erroneous codewords
#ifndef QRCODE_TINY_ECC
	#define QRCODE_TINY_ECC				QRCODE_ECC_LOW
#endif
// Mask pattern
// - QRCODE_MASK_0 ................ (i + j) % 2 = 0
// - QRCODE_MASK_1 ................ i % 2 = 0
// - QRCODE_MASK_2 ................ j % 3 = 0
// - QRCODE_MASK_3 ................ (i + j) % 3 = 0
// - QRCODE_MASK_4 ................ (i / 2 + j / 3) % 2 = 0
// - QRCODE_MASK_5 ................ (i * j) % 2 + (i * j) % 3 = 0
// - QRCODE_MASK_6 ................ ((i * j) % 3 + i * j) % 2 = 0
// - QRCODE_MASK_7 ................ ((i * j) % 3 + i + j) % 2 = 0
#ifndef QRCODE_TINY_MASK
	#define QRCODE_TINY_MASK 			QRCODE_MASK_0
#endif

//-----------------------------------------------------------------------------
// VIDEO & CINEMATIC MODULES
//-----------------------------------------------------------------------------

// MGV player options (see engine/src/mgv/mgv.txt)
#ifndef MGV_HAS_HEADER
	#define MGV_HAS_HEADER				TRUE	// The videos have a header (msximg -head short or full)
#endif
#ifndef MGV_USE_DOUBLE_BUFFER
	#define MGV_USE_DOUBLE_BUFFER		FALSE	// Decode in the hidden page (msximg -double)
#endif
#ifndef MGV_FORMAT_WIDTH
	#define MGV_FORMAT_WIDTH			256		// Pixels of a line: 256 (Screen 5, 8 and 10 to 12) or 512 (Screen 6 and 7)
#endif
#ifndef MGV_FORMAT_BPP
	#define MGV_FORMAT_BPP				4		// Bits per pixel: 2 (Screen 6), 4 (Screen 5 and 7) or 8 (Screen 8 and 10 to 12)
#endif
#ifndef MGV_FORMAT_POS_Y
	#define MGV_FORMAT_POS_Y			0		// First line of the video on the screen
#endif

// MGC player options (see engine/src/mgc/mgc.txt)
#ifndef MGC_USE_TILE
	#define MGC_USE_TILE				TRUE	// Tile operators
#endif
#ifndef MGC_USE_SPRITE
	#define MGC_USE_SPRITE				TRUE	// Sprite operators
#endif
#ifndef MGC_USE_PRINT
	#define MGC_USE_PRINT				TRUE	// Text operators (the ones of the text frame need PRINT_USE_FRAME)
#endif
#ifndef MGC_USE_PALETTE
	#define MGC_USE_PALETTE				TRUE	// Palette operators [MSX2/2+/TR]
#endif
#ifndef MGC_USE_AUDIO
	#define MGC_USE_AUDIO				TRUE	// Music and sound effect operators
#endif
#ifndef MGC_USE_MOVIE
	#define MGC_USE_MOVIE				TRUE	// Movie operators (MGV player) [MSX2/2+/TR]
#endif
#ifndef MGC_TASK_MAX
	#define MGC_TASK_MAX				10		// Number of tasks at the same time
#endif
#ifndef MGC_CALL_MAX
	#define MGC_CALL_MAX				4		// Number of nested sub-routines
#endif
// Format of the compressed assets
// - MGC_COMPRESS_NONE ............ No compression
// - MGC_COMPRESS_PLETTER ......... Pletter
// - MGC_COMPRESS_BITBUSTER ....... Bitbuster
// - MGC_COMPRESS_ZX0 ............. ZX0
#ifndef MGC_COMPRESS
	#define MGC_COMPRESS				MGC_COMPRESS_PLETTER
#endif

//-----------------------------------------------------------------------------
// DEBUG & PROFILE
//-----------------------------------------------------------------------------

// Debugger options
// - DEBUG_DISABLE ................ No debug tool
// - DEBUG_EMULICIOUS ............. Debug features for Emulicious
// - DEBUG_OPENMSX ................ Debug features for openMSX using 'debugdevice' extension
// - DEBUG_OPENMSX_P .............. Debug features for openMSX using PVM script (tools/script/openMSX/debugger_pvm.tcl)
#ifndef DEBUG_TOOL
	#define DEBUG_TOOL					DEBUG_DISABLE
#endif
// Profiler options
// - PROFILE_DISABLE .............. No profile tool
// - PROFILE_OPENMSX_G ............ Profiler features for openMSX using Grauw script (tools/script/openMSX/profiler_grauw.tcl)
// - PROFILE_OPENMSX_S ............ Profiler features for openMSX using Salutte script (tools/script/openMSX/profiler_salutte.tcl)
#ifndef PROFILE_TOOL
	#define PROFILE_TOOL				PROFILE_DISABLE
#endif
#ifndef PROFILE_LEVEL
	#define PROFILE_LEVEL				10
#endif
