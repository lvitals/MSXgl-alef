// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// Pletter unpacker to the 128 KB of VRAM
//  A file of its own: only the programs that call it have it
//─────────────────────────────────────────────────────────────────────────────
#include "pletter.h"
#include "asm.h"
#include "system_port.h"

#if (UNPACK_VRAM_128K)
// Write a byte from the source (an __asm__ fragment)
__asm
	.macro	PLETTER_LITERAL
	ld c,P_VDP_DATA
	outi
	inc e
	call z,UnpackVRAM_Page
	.endm
__endasm;

//-----------------------------------------------------------------------------
// Unpack Pletter compressed data to the 128 KB of VRAM
UNPACK_VRAM_DEFINE(Pletter)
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
		push ix
#if (PLETTER_LENGTHINDATA)
		inc hl
		inc hl
#endif
		// Initialization
		ld a,(hl)
		inc hl
		exx
		ld de,0
		add a,a
		inc a
		rl e
		add a,a
		rl e
		add a,a
		rl e
		rl e
		ld hl,+ple_modes
		add hl,de
		ld e,(hl)
		ld ixl,e
		inc hl
		ld e,(hl)
		ld ixh,e
		ld e,1
		exx
		ld iy,+ple_loop
		// Main depack loop
	ple_literal:
		PLETTER_LITERAL
	ple_loop:
		add a,a
		call z,Pletter_GetBit
		jr nc,ple_literal
		// Compressed data
		exx
		ld h,d
		ld l,e
	ple_getlen:
		add a,a
		call z,Pletter_GetBitExx
		jr nc,ple_lenok
	ple_lus:
		add a,a
		call z,Pletter_GetBitExx
		adc hl,hl
		jr c,ple_Depack_out
		add a,a
		call z,Pletter_GetBitExx
		jr nc,ple_lenok
		add a,a
		call z,Pletter_GetBitExx
		adc hl,hl
		jp c,ple_Depack_out
		add a,a
		call z,Pletter_GetBitExx
		jp c,ple_lus
	ple_lenok:
		inc hl
		exx
		ld c,(hl)
		inc hl
		ld b,0
		bit 7,c
		jp z,ple_offsok
		jp (ix)
	ple_mode7:
		add a,a
		call z,Pletter_GetBit
		rl b
	ple_mode6:
		add a,a
		call z,Pletter_GetBit
		rl b
	ple_mode5:
		add a,a
		call z,Pletter_GetBit
		rl b
	ple_mode4:
		add a,a
		call z,Pletter_GetBit
		rl b
	ple_mode3:
		add a,a
		call z,Pletter_GetBit
		rl b
	ple_mode2:
		add a,a
		call z,Pletter_GetBit
		rl b
		add a,a
		call z,Pletter_GetBit
		jr nc,ple_offsok
		or a
		inc b
		res 7,c
	ple_offsok:
		inc bc
		push hl
		exx
		push hl
		exx
		ld l,e
		ld h,d
		sbc hl,bc
		pop bc
		call UnpackVRAM_Copy
		pop hl
		jp (iy)
		// Depacker exit
	ple_Depack_out:
		pop ix
		jp UnpackVRAM_End
	ple_modes:
		.dw ple_offsok
		.dw ple_mode2
		.dw ple_mode3
		.dw ple_mode4
		.dw ple_mode5
		.dw ple_mode6
		.dw ple_mode7
	__endasm;
}
#endif // (UNPACK_VRAM_128K)
