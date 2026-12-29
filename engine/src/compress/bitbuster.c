// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │  ▄▄▄  ▄  ▄▄  ▄▄             ▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██▄▀ ▄  ██▀ ██▄  ██ █  ██▀ ██▀ ▄███ ██▄▀
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ██▄▀ ██ ▀█▄ ██▄▀ ▀█▄█ ▄██  ▀█▄ ▀█▄▄ ██
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// Bitbuster v1.2 - (c) 2002-2003  Team Bomba
//─────────────────────────────────────────────────────────────────────────────
#include "bitbuster.h"
#include "system_port.h"
#include "vdp.h"
#include "asm.h"

//=============================================================================
// OPTIONS VALIDATION
//=============================================================================

// BITBUSTER_WRITE_MODE
#ifndef BITBUSTER_WRITE_MODE
	#warning BITBUSTER_WRITE_MODE is not defined in "msxgl_config.h"! Default value will be used: TRUE
	#define BITBUSTER_WRITE_MODE	BITBUSTER_WRITE_SAFE
#endif

// VRAM write timing mode
#if (BITBUSTER_WRITE_MODE == BITBUSTER_WRITE_SAFE)
	#define WRITE_NOP	nop
#elif (BITBUSTER_WRITE_MODE == BITBUSTER_WRITE_QUICK)
	#define WRITE_NOP	
#endif
// The VDP of the MSX1 needs 29 cc between two accesses
#if ((MSX_VERSION & MSX_1) && (BITBUSTER_WRITE_MODE == BITBUSTER_WRITE_SAFE))
	#define WRITE_MSX1	or 0
#else
	#define WRITE_MSX1
#endif

//=============================================================================
// FUNCTIONS
//=============================================================================

//-----------------------------------------------------------------------------
// Unpack Bitbuster compressed data to a RAM buffer
// GET_BIT_FROM_BITSTREAM (an __asm__ fragment)
__asm
	.macro	GET_BIT_FROM_BITSTREAM
	add a,a
	jp nz,9f
	ld a,(hl)
	inc hl
	rla
	9:
	.endm
__endasm;

__NAKED void Bitbuster_UnpackToRAM(const void* source, void* dest)
{
	// source: (SP+2), dest: (SP+4)
	__asm
		ld iy,0
		add iy,sp
		ld l,(iy+2)
		ld h,(iy+3)	// source
		ld e,(iy+4)
		ld d,(iy+5)	// dest
		// Macro to get a bit from the bitstream
		// Carry if bit is set, nocarry if bit is clear
		// Must be entered with second registerset switched in!
		// In: HL: source
		// DE: destination
	depack:
		inc hl	// Skip original file length
		inc hl	// Which is stored in 4 bytes
		inc hl
		inc hl
		ld a,128
		exx
		ld de,1
		exx
	depack_loop:
		GET_BIT_FROM_BITSTREAM	// Get compression type bit
		jp c,output_compressed	// If set, we got lz77 compression
		ldi	// Copy byte from compressed data to destination (literal byte)
		// unrolled for extra speed
		GET_BIT_FROM_BITSTREAM	// Get compression type bit
		jp c,output_compressed	// If set, we got lz77 compression
		ldi	// Copy byte from compressed data to destination (literal byte)
		GET_BIT_FROM_BITSTREAM	// Get compression type bit
		jp c,output_compressed	// If set, we got lz77 compression
		ldi	// Copy byte from compressed data to destination (literal byte)
		jp depack_loop
		// handle compressed data
	output_compressed:
		ld c,(hl)	// Get lowest 7 bits of offset, plus offset extension bit
		inc hl	// To next byte in compressed data
	output_match:
		ld b,0
		bit 7,c
		jr z,output_match1	// No need to get extra bits if carry not set
		GET_BIT_FROM_BITSTREAM	// Get offset bit 10
		rl b
		GET_BIT_FROM_BITSTREAM	// Get offset bit 9
		rl b
		GET_BIT_FROM_BITSTREAM	// Get offset bit 8
		rl b
		GET_BIT_FROM_BITSTREAM	// Get offset bit 7
		jp c,output_match1	// Since extension mark already makes bit 7 set
		res 7,c	// Only clear it if the bit should be cleared
	output_match1:
		inc bc
		// return a gamma-encoded value
		// length returned in HL
		exx	// To second register set!
		ld h,d
		ld l,e	// Initial length to 1
		ld b,e	// Bitcount to 1
		// determine number of bits used to encode value
	get_gamma_value_size:
		exx
		GET_BIT_FROM_BITSTREAM	// Get more bits
		exx
		jr nc,get_gamma_value_size_end	// If bit not set, bitlength of remaining is known
		inc b	// Increase bitcount
		jp get_gamma_value_size	// Repeat...
	get_gamma_value_bits:
		exx
		GET_BIT_FROM_BITSTREAM	// Get next bit of value from bitstream
		exx
		adc hl,hl	// Insert new bit in HL
	get_gamma_value_size_end:
		djnz get_gamma_value_bits	// Repeat if more bits to go
	get_gamma_value_end:
		inc hl	// Length was stored as length-2 so correct this
		exx	// Back to normal register set
		ret c
		// HL' = length
		push hl	// Address compressed data on stack
		exx
		push hl	// Match length on stack
		exx
		ld h,d
		ld l,e	// Destination address in HL...
		sbc hl,bc	// Calculate source address
		pop bc	// Match length from stack
		ldir	// Transfer data
		pop hl	// Address compressed data back from stack
		GET_BIT_FROM_BITSTREAM	// Get compression type bit
		jp c,output_compressed	// If set, we got lz77 compression
		ldi	// Copy byte from compressed data to destination (literal byte)
		GET_BIT_FROM_BITSTREAM	// Get compression type bit
		jp c,output_compressed	// If set, we got lz77 compression
		ldi	// Copy byte from compressed data to destination (literal byte)
		jp depack_loop
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Unpack Bitbuster compressed data directly to VRAM
// Only first 16 KB of VRAM can be use as destination (0000-3FFF)
__NAKED void Bitbuster_UnpackToVRAM_16K(const void* source, u16 dest)
{
	// source: (SP+2), dest: (SP+4)
	__asm
		ld iy,0
		add iy,sp
		ld l,(iy+2)
		ld h,(iy+3)	// source
		ld e,(iy+4)
		ld d,(iy+5)	// dest
		// -----------------------------------------------------------
		// BitBuster v1.2 VRAM Depacker v1.1 - 16Kb version
		// by  Metalion (22-02-2008, 16:54)
		// https://msx.org/forum/development/msx-development/bitbuster-depack-vram?page=7
		// HL = RAM/ROM source
		// DE = VRAM destination
		// -----------------------------------------------------------
		di
#if ((VDP_USE_VALIDATOR) && !(MSX_VERSION & MSX_1))
		// Reset VRAM address bit 14 to 16 (in R#14)
		xor a
		out (P_VDP_REG),a
		ld a,+VDP_REG(14)
		out (P_VDP_REG),a
#endif
		// VRAM address setup
		ld a,e
		out (P_VDP_1),a
		ld a,d
		or 0x40
		out (P_VDP_1),a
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
	v_Depack_loop:
		add a,a
		jp nz,nxt0
		ld a,(hl)
		inc hl
		rla
	nxt0:
		jp c,v_Compressed
		ld c,+P_VDP_0
		outi
		inc de
		jp v_Depack_loop
		// Compressed data
	v_Compressed:
		ld c,(hl)
		inc hl
	v_Match:
		ld b,0
		bit 7,c
		jr z,v_Match1
		add a,a
		jp nz,nxt1
		ld a,(hl)
		inc hl
		rla
	nxt1:
		rl b
		add a,a
		jp nz,nxt2
		ld a,(hl)
		inc hl
		rla
	nxt2:
		rl b
		add a,a
		jp nz,nxt3
		ld a,(hl)
		inc hl
		rla
	nxt3:
		rl b
		add a,a
		jp nz,nxt4
		ld a,(hl)
		inc hl
		rla
	nxt4:
		jp c,v_Match1
		res 7,c
	v_Match1:
		inc bc
		exx
		ld h,d
		ld l,e
		ld b,e
	v_Gamma_size:
		exx
		add a,a
		jp nz,nxt5
		ld a,(hl)
		inc hl
		rla
	nxt5:
		exx
		jp nc,v_Gamma_size_end
		inc b
		jp v_Gamma_size
	v_Gamma_bits:
		exx
		add a,a
		jp nz,nxt6
		ld a,(hl)
		inc hl
		rla
	nxt6:
		exx
		adc hl,hl
	v_Gamma_size_end:
		djnz v_Gamma_bits
	v_Gamma_end:
		inc hl
		exx
		jp c,v_Depack_out
		push hl
		exx
		push hl
		exx
		ld h,d
		ld l,e
		sbc hl,bc
		pop bc
		push af
	loop:
		ld a,l
		out (P_VDP_1),a	// 12 cc ~~~~~~~~~~
		ld a,h	// 5 cc
		WRITE_NOP	// 5 cc
		out (P_VDP_1),a	// 12 cc ~~~~~~~~~~
		WRITE_NOP	// 5 cc
		WRITE_NOP	// 5 cc
		WRITE_MSX1	// 8 cc
		in a,(P_VDP_0)	// 12 cc ~~~~~~~~~~
		ex af,af				//  5 cc
		ld a,e	// 5 cc
		WRITE_MSX1	// 8 cc
		out (P_VDP_1),a	// 12 cc ~~~~~~~~~~
		ld a,d	// 5 cc
		or 0x40	// 5 cc
		out (P_VDP_1),a	// 12 cc ~~~~~~~~~~
		ex af,af				//  5 cc
		WRITE_NOP	// 5 cc
		WRITE_MSX1	// 8 cc
		out (P_VDP_0),a	// 12 cc ~~~~~~~~~~
		inc de
		cpi
		jp pe,loop
		pop af
		pop hl
		jp v_Depack_loop
		// Depacker exit
	v_Depack_out:
		ei
		ret
		ret
	__endasm;
}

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
