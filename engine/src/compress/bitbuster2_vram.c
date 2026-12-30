// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// Bitbuster 2 unpacker to VRAM (Copyright (c) Arjan Bakker, MIT License: see bitbuster2.c)
//  A file of its own: only the programs that call it have it
//─────────────────────────────────────────────────────────────────────────────
#include "bitbuster2.h"
#include "asm.h"
#include "system_port.h"

// Get a bit from the bitstream (an __asm__ fragment): carry if the bit is set
__asm
	.macro	BITBUSTER2_GET_BIT
	add a,a
	jp nz,9f
	ld a,(hl)
	inc hl
	rla
	9:
	.endm
__endasm;

// Write a byte from the source (an __asm__ fragment)
__asm
	.macro	BITBUSTER2_LITERAL
	ld c,P_VDP_DATA
	outi
	inc e
	call z,UnpackVRAM_Page
	.endm
__endasm;

//-----------------------------------------------------------------------------
// Unpack Bitbuster 2 compressed data to VRAM (all its blocks)
UNPACK_VRAM_DEFINE(Bitbuster2)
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
		ld a,(hl)	// number of blocks
		inc hl
	vram_next_block:
		inc hl	// skip the size of the block
		inc hl
		push af
		call vram_depack_block
		pop af
		dec a
		jr nz,vram_next_block
		jp UnpackVRAM_End
	vram_depack_block:
		ld a,128
	vram_depack_loop:
		BITBUSTER2_GET_BIT	// get compression type bit
		jp c,vram_output_compressed	// if set, we got lz77 compression
		BITBUSTER2_LITERAL	// write byte from compressed data (literal byte)
		BITBUSTER2_GET_BIT	// get compression type bit
		jp c,vram_output_compressed	// if set, we got lz77 compression
		BITBUSTER2_LITERAL	// write byte from compressed data (literal byte)
		BITBUSTER2_GET_BIT	// get compression type bit
		jp c,vram_output_compressed	// if set, we got lz77 compression
		BITBUSTER2_LITERAL	// write byte from compressed data (literal byte)
		jp vram_depack_loop
		// handle compressed data
	vram_output_compressed:
		// calculate length value
		ld bc,1
	vram_get_gamma_value:
		BITBUSTER2_GET_BIT	// get more bits
		jr nc,vram_get_gamma_value_end
		BITBUSTER2_GET_BIT	// get next bit of value from bitstream
		rl c
		rl b
		jp nc,vram_get_gamma_value	// repeat unless overflow occurred (=end of block marker)
		ret
	vram_get_gamma_value_end:
		// ld 		iyh, b
		.db 0xFD,0x60
		// ld 		iyl, c
		.db 0xFD,0x69
		ld c,(hl)	// get lowest 7 bits of offset, plus offset extension bit
		inc hl	// to next byte in compressed data
		ld b,0
		bit 7,c
		jr z,vram_output_match1	// no need to get extra bits if carry not set
		BITBUSTER2_GET_BIT	// get offset bit 10
		rl b
		BITBUSTER2_GET_BIT	// get offset bit 9
		rl b
		BITBUSTER2_GET_BIT	// get offset bit 8
		rl b
		BITBUSTER2_GET_BIT	// get offset bit 7
		jp c,vram_output_match2	// since extension mark already makes bit 7 set
		res 7,c	// only clear it if the bit should be cleared
	vram_output_match1:
		scf
	vram_output_match2:
		push hl	// address compressed data on stack
		ld h,d
		ld l,e	// destination address in HL...
		sbc hl,bc	// calculate source address, keep the required CF in mind! (length was stored length-2)
		// ld 		b, iyh
		.db 0xFD,0x44
		// ld 		c, iyl
		.db 0xFD,0x4D
		inc bc	// length was stored length-2
		call UnpackVRAM_Copy	// transfer data
		pop hl	// address compressed data back from stack
		BITBUSTER2_GET_BIT	// get compression type bit
		jp c,vram_output_compressed	// if set, we got lz77 compression
		BITBUSTER2_LITERAL	// write byte from compressed data (literal byte)
		BITBUSTER2_GET_BIT	// get compression type bit
		jp c,vram_output_compressed	// if set, we got lz77 compression
		BITBUSTER2_LITERAL	// write byte from compressed data (literal byte)
		jp vram_depack_loop
	__endasm;
}
