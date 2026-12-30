// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// ZX0 unpacker to VRAM
//  A file of its own: only the programs that call it have it
//─────────────────────────────────────────────────────────────────────────────
#include "zx0.h"
#include "asm.h"
#include "system_port.h"

//-----------------------------------------------------------------------------
// Unpack ZX0 compressed data to VRAM
// "Standard" version whatever ZX0_MODE: most of the time is spent with the VDP
UNPACK_VRAM_DEFINE(ZX0)
{
	// source: (SP+2), destLow: (SP+4), destHigh: (SP+6)
	__asm
		ld iy,0
		add iy,sp
		ld l,(iy+2)
		ld h,(iy+3)	// source
		ld e,(iy+4)
		ld d,(iy+5)	// destLow
		ld c,(iy+6)	// destHigh (not used with 16 KB)
		call UnpackVRAM_Begin
		call dzx0v_standard
		jp UnpackVRAM_End
	dzx0v_standard:
		ld bc,0xFFFF	// preserve default offset 1
		push bc
		inc bc
		ld a,0x80
	dzx0v_literals:
		call dzx0v_elias	// obtain length
		call UnpackVRAM_Write	// copy literals
		add a,a	// copy from last offset or new offset?
		jr c,dzx0v_new_offset
		call dzx0v_elias	// obtain length
	dzx0v_copy:
		ex (sp),hl	// preserve source, restore offset
		push hl	// preserve offset
		add hl,de	// calculate destination - offset
		call UnpackVRAM_Copy	// copy from offset
		pop hl	// restore offset
		ex (sp),hl	// preserve offset, restore source
		add a,a	// copy from literals or new offset?
		jr nc,dzx0v_literals
	dzx0v_new_offset:
		pop bc	// discard last offset
		ld c,0xFE	// prepare negative offset
		call dzx0v_elias_loop	// obtain offset MSB
		inc c
		ret z	// check end marker
		ld b,c
		ld c,(hl)	// obtain offset LSB
		inc hl
		rr b	// last offset bit becomes first length bit
		rr c
		push bc	// preserve new offset
		ld bc,1	// obtain length
		call nc,dzx0v_elias_backtrack
		inc bc
		jr dzx0v_copy
	dzx0v_elias:
		inc c	// interlaced Elias gamma coding
	dzx0v_elias_loop:
		add a,a
		jr nz,dzx0v_elias_skip
		ld a,(hl)	// load another group of 8 bits
		inc hl
		rla
	dzx0v_elias_skip:
		ret c
	dzx0v_elias_backtrack:
		add a,a
		rl c
		rl b
		jr dzx0v_elias_loop
	__endasm;
}
