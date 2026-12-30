// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// Bitbuster unpacker to the 128 KB of VRAM
//  A file of its own: only the programs that call it have it
//─────────────────────────────────────────────────────────────────────────────
#include "bitbuster.h"
#include "asm.h"
#include "system_port.h"

#if (UNPACK_VRAM_128K)
// Write a byte from the source (an __asm__ fragment)
__asm
	.macro	BITBUSTER_LITERAL
	ld c,P_VDP_DATA
	outi
	inc e
	call z,UnpackVRAM_Page
	.endm
__endasm;

//-----------------------------------------------------------------------------
// Unpack Bitbuster compressed data to the 128 KB of VRAM
UNPACK_VRAM_DEFINE(Bitbuster)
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
		// Skips 4 bytes data header
		inc hl
		inc hl
		inc hl
		inc hl
		// Initialization
		ld a,128
		exx
		ld de,1
		exx
		// Main depack loop
	bit_Depack_loop:
		add a,a
		jp nz,bit_nxt0
		ld a,(hl)
		inc hl
		rla
	bit_nxt0:
		jp c,bit_Compressed
		BITBUSTER_LITERAL
		jp bit_Depack_loop
		// Compressed data
	bit_Compressed:
		ld c,(hl)
		inc hl
	bit_Match:
		ld b,0
		bit 7,c
		jr z,bit_Match1
		add a,a
		jp nz,bit_nxt1
		ld a,(hl)
		inc hl
		rla
	bit_nxt1:
		rl b
		add a,a
		jp nz,bit_nxt2
		ld a,(hl)
		inc hl
		rla
	bit_nxt2:
		rl b
		add a,a
		jp nz,bit_nxt3
		ld a,(hl)
		inc hl
		rla
	bit_nxt3:
		rl b
		add a,a
		jp nz,bit_nxt4
		ld a,(hl)
		inc hl
		rla
	bit_nxt4:
		jp c,bit_Match1
		res 7,c
	bit_Match1:
		inc bc
		exx
		ld h,d
		ld l,e
		ld b,e
	bit_Gamma_size:
		exx
		add a,a
		jp nz,bit_nxt5
		ld a,(hl)
		inc hl
		rla
	bit_nxt5:
		exx
		jp nc,bit_Gamma_size_end
		inc b
		jp bit_Gamma_size
	bit_Gamma_bits:
		exx
		add a,a
		jp nz,bit_nxt6
		ld a,(hl)
		inc hl
		rla
	bit_nxt6:
		exx
		adc hl,hl
	bit_Gamma_size_end:
		djnz bit_Gamma_bits
	bit_Gamma_end:
		inc hl
		exx
		jp c,UnpackVRAM_End
		push hl
		exx
		push hl
		exx
		ld h,d
		ld l,e
		sbc hl,bc
		pop bc
		call UnpackVRAM_Copy
		pop hl
		jp bit_Depack_loop
	__endasm;
}
#endif // (UNPACK_VRAM_128K)
