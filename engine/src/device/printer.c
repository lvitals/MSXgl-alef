// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │  
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘  
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// User input handler using direct access to ports
//─────────────────────────────────────────────────────────────────────────────

//=============================================================================
// INCLUDES
//=============================================================================

#include "msxgl.h"
#include "device/printer.h"
#include "asm.h"

//=============================================================================
// DEFINES
//=============================================================================

//=============================================================================
// READ-ONLY DATA
//=============================================================================

//=============================================================================
// MEMORY DATA
//=============================================================================

//=============================================================================
// FUNCTIONS
//=============================================================================

//-----------------------------------------------------------------------------
// Check of the printer is connected and ready
__NAKED bool Printer_CheckReady()
{
	__asm
		in a,(P_LPT_CONTROL)
		rrca
		rrca
		jr c,check_notready
		ld a,+TRUE
		ld l,a
		ld h,0
		ret
	check_notready:
		xor a
		ld l,a
		ld h,0
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Send a character to printer using direct IO port access
__NAKED void Printer_SendChar(u8 chr)
{
	// chr: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld l,(iy+2)	// chr
	sendchar_start:
		in a,(P_LPT_CONTROL)
		rrca
		rrca
		jr c,sendchar_start
		ld a,l
		out (P_LPT_DATA),a	// Set character to data port
		xor a
		out (P_LPT_CONTROL),a	// Generate strobe
		dec a
		out (P_LPT_CONTROL),a	// Send character
		ret
	__endasm;
}
