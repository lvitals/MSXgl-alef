// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │  ▄▄▄▄           ▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │   ██  ▄█▀▄ ▄█▀▄ ██
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │   ██  ▀█▄▀ ▀█▄▀ ▀█▄
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// TCL module to communicate with the Programmable Device
//   Based on Pedro de Medeiros "pvmm" works
//   https://github.com/pvmm/openmsx-tcl-bridge/tree/main
//─────────────────────────────────────────────────────────────────────────────
#include "core.h"
#include "tcl.h"

//=============================================================================
// FUNCTIONS
//=============================================================================

//-----------------------------------------------------------------------------
// Send command to TCL engine
__NAKED void TCL_Send(const TCL_Data* data)
{
	// data: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld l,(iy+2)
		ld h,(iy+3)	// data
		// Write data address to I/O port 0x06
		ld c,6
		out (c),l
		out (c),h
		ret
	__endasm;
}
