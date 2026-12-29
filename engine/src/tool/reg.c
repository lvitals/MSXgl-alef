// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │  ▄▄▄▄           ▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │   ██  ▄█▀▄ ▄█▀▄ ██
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │   ██  ▀█▄▀ ▀█▄▀ ▀█▄
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
#include "reg.h"

//=============================================================================
// MEMORY DATA
//=============================================================================

// Data to store z80 registers
Registers g_Registers;

//=============================================================================
// FUNCTIONS
//=============================================================================

//-----------------------------------------------------------------------------
// Set z80 register according to <Registers_Data> structure values
__NAKED void Registers_Apply()
{
	__asm
		ld ix,(g_Registers+ 0)
		ld iy,(g_Registers+ 2)
		.globl Registers_ApplyBase
	Registers_ApplyBase:
		ld hl,(g_Registers+ 4)
		ld de,(g_Registers+ 6)
		ld bc,(g_Registers+ 8)
		ld a,(g_Registers+10)
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Set <Registers_Data> structure data from z80 register values
__NAKED void Registers_Store()
{
	__asm
		ld (g_Registers+ 0),ix
		ld (g_Registers+ 2),iy
		.globl Registers_StoreBase
	Registers_StoreBase:
		ld (g_Registers+ 4),hl
		ld (g_Registers+ 6),de
		ld (g_Registers+ 8),bc
		ld (g_Registers+10),a
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Call BDOS function after setting registers from g_Registers data structure
void Registers_CallBDOS()
{
	__asm
		push ix
	__endasm;
	Registers_Apply();
	Call(BDOS);
	Registers_Store();
	__asm
		pop ix
	__endasm;
}

