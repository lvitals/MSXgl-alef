// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │  ▄▄▄   ▄▄   ▄▄▄ 
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██ █ ██ █ ▀█▄  
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ██▄▀ ▀█▄▀ ▄▄█▀ 
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘  
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// MSX-DOS 2 Memory Mapper extension BIOS routines
//
// References:
// - http://map.grauw.nl/resources/dos2_environment.php
// - https://www.msx.org/wiki/Extended_Bios#004h_.284.29_-_Memory_Mapper_.28MSX-DOS_2.29
//─────────────────────────────────────────────────────────────────────────────

//=============================================================================
// INCLUDES
//=============================================================================

#include "core.h"
#include "extbios.h"
#include "dos_mapper.h"
#include "asm.h"

//=============================================================================
// VARIABLES
//=============================================================================

// Memory Mappers variable table
DOS_VarTable* g_DOS_VarTable = NULL;

// Start address of jump table
u16 g_DOS_JumpTable = NULL;

//=============================================================================
// FUNCTIONS
//=============================================================================

//-----------------------------------------------------------------------------
// Call the mapper support routine pointed by HL
__NAKED void DOSMapper_CallHL()
{
	__asm
		jp (hl)
	__endasm;
}

//-----------------------------------------------------------------------------
// Call the mapper support routine pointed by IY
__NAKED void DOSMapper_CallIY()
{
	__asm
		jp (iy)
	__endasm;
}

//-----------------------------------------------------------------------------
// Initialize DOS extended BIOS
__NAKED bool DOSMapper_Init()
{
	__asm
		push ix
		call init_extbios
		pop ix
		ld l,a
		ld h,0
		ret
	init_extbios:
		ld a,(M_HOKVLD)
		and 0x01
		ret z	// Extended BIOS not installed. Return FALSE
		xor a
		ld d,+EXTBIOS_MEMMAPPER	// DOS Mapper device
		ld e,+DOS_FUNC_GET	// Device function 1
		call M_EXTBIO
		or a
		ret z	// Mapper variable routines are not available. Return FALSE
		ld (g_DOS_VarTable),hl
		xor a
		ld d,+EXTBIOS_MEMMAPPER	// DOS Mapper device
		ld e,+DOS_FUNC_CALL	// Device function 2
		call M_EXTBIO
		or a
		ret z	// Mapper support routines are not available. Return FALSE
		ld (g_DOS_JumpTable),hl
		ld a,0xFF	// Return TRUE
		ret	// Return value in A
	__endasm;
}

//-----------------------------------------------------------------------------
// Allocate a segment
__NAKED bool DOSMapper_Alloc(u8 type, u8 slot, DOS_Segment* seg) // Stack: 4 bytes
{
	// type: (SP+2), slot: (SP+4), seg: (SP+6)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// type
		ld b,(iy+4)	// slot
		push ix	// Backup the frame pointer
		ld hl,(g_DOS_JumpTable)
		// ld		de, #DOS_ALL_SEG 	// Not needed because DOS_ALL_SEG == 0
		// add		hl, de
		call DOSMapper_CallHL	// Call ALL_SEG
		pop ix	// Restore the frame pointer
		jr c,alloc_error
		ld iy,0
		add iy,sp
		ld l,(iy+6)
		ld h,(iy+7)	// Segment sctruct address
		ld (hl),a	// Store segment number
		inc hl
		ld (hl),b	// Store slot number
		ld hl,0xFF	// Return TRUE
		ret
	alloc_error:
		ld hl,0	// Return FALSE
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Free a segment
__NAKED bool DOSMapper_Free(u8 seg, u8 slot)
{
	// seg: (SP+2), slot: (SP+4)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// seg
		ld l,(iy+4)	// slot
		push ix	// Backup the frame pointer
		ld b,l
		ld hl,(g_DOS_JumpTable)
		ld de,+DOS_FRE_SEG
		add hl,de
		call DOSMapper_CallHL	// Call FRE_SEG
		ld a,0
		adc 0xFF
		pop ix	// Restore the frame pointer
		ld l,a
		ld h,0
		ret	// Return value in A
	__endasm;
}

//-----------------------------------------------------------------------------
// Read byte from given address
__NAKED u8 DOSMapper_ReadByte(u8 seg, u16 addr) // preserve BC, IX
{
	// seg: (SP+2), addr: (SP+4)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// seg
		ld e,(iy+4)
		ld d,(iy+5)	// addr
		ex de,hl	// Address in HL
		ld iy,(g_DOS_JumpTable)
		ld de,+DOS_RD_SEG
		add iy,de
		call DOSMapper_CallIY	// Call RD_SEG
		ei
		ld l,a
		ld h,0
		ret	// Return value in A
	__endasm;
}

//-----------------------------------------------------------------------------
// Write byte to given address
__NAKED void DOSMapper_WriteByte(u8 seg, u16 addr, u8 val)
{
	// seg: (SP+2), addr: (SP+4), val: (SP+6)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// seg
		ld l,(iy+4)
		ld h,(iy+5)	// Address in HL
		ld e,(iy+6)	// Val in E
		ld iy,(g_DOS_JumpTable)
		ld bc,+DOS_WR_SEG
		add iy,bc
		call DOSMapper_CallIY	// Call WR_SEG
		ei
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Select a segment on the corresponding memory page at the specified address
__NAKED void DOSMapper_SetPage(u8 page, u8 seg)
{
	// page: (SP+2), seg: (SP+4)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// page
		ld l,(iy+4)	// seg
		rrca
		rrca
		ld h,a
		ld a,l
		// ld		l, #0 // (seem not needed)
		ld iy,(g_DOS_JumpTable)
		ld de,+DOS_PUT_PH
		add iy,de
		jp (iy)	// Call PUT_PH
	__endasm;
}

//-----------------------------------------------------------------------------
// Select a segment on page 0 (0000h~3FFFh)
__NAKED void DOSMapper_SetPage0(u8 seg)
{
	// seg: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// seg
		ld hl,(g_DOS_JumpTable)
		ld de,+DOS_PUT_P0
		add hl,de
		jp (hl)	// Call PUT_P0
	__endasm;
}

//-----------------------------------------------------------------------------
// Select a segment on page 1 (4000h~7FFFh)
__NAKED void DOSMapper_SetPage1(u8 seg)
{
	// seg: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// seg
		ld hl,(g_DOS_JumpTable)
		ld de,+DOS_PUT_P1
		add hl,de
		jp (hl)	// Call PUT_P1
	__endasm;
}

//-----------------------------------------------------------------------------
// Select a segment on page 2 (8000h~BFFFh)
__NAKED void DOSMapper_SetPage2(u8 seg)
{
	// seg: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// seg
		ld hl,(g_DOS_JumpTable)
		ld de,+DOS_PUT_P2
		add hl,de
		jp (hl)	// Call PUT_P2
	__endasm;
}

//-----------------------------------------------------------------------------
// Get the selected segment number on the corresponding memory page at the specified address
__NAKED u8 DOSMapper_GetPage(u8 page)
{
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// page
		rrca
		rrca
		ld h,a
		ld iy,(g_DOS_JumpTable)
		ld de,+DOS_GET_PH
		add iy,de
		call DOSMapper_CallIY	// Call GET_PH
		ld l,a
		ld h,0
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Get the segment number on page 0 (0000h~3FFFh)
__NAKED u8 DOSMapper_GetPage0()
{
	__asm
		ld iy,(g_DOS_JumpTable)
		ld de,+DOS_GET_P0
		add iy,de
		call DOSMapper_CallIY	// Call GET_P0
		ld l,a
		ld h,0
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Get the segment number on page 1 (4000h~7FFFh)
__NAKED u8 DOSMapper_GetPage1()
{
	__asm
		ld iy,(g_DOS_JumpTable)
		ld de,+DOS_GET_P1
		add iy,de
		call DOSMapper_CallIY	// Call GET_P1
		ld l,a
		ld h,0
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Get the segment number on page 2 (8000h~BFFFh)
__NAKED u8 DOSMapper_GetPage2()
{
	__asm
		ld iy,(g_DOS_JumpTable)
		ld de,+DOS_GET_P2
		add iy,de
		call DOSMapper_CallIY	// Call GET_P2
		ld l,a
		ld h,0
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Get the segment number on page 3 (C000h~FFFFh)
__NAKED u8 DOSMapper_GetPage3()
{
	__asm
		ld iy,(g_DOS_JumpTable)
		ld de,+DOS_GET_P3
		add iy,de
		call DOSMapper_CallIY	// Call GET_P3
		ld l,a
		ld h,0
		ret
	__endasm;
}
