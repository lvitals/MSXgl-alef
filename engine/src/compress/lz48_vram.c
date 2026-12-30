// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// LZ48 unpacker to VRAM
//  A file of its own: only the programs that call it have it
//─────────────────────────────────────────────────────────────────────────────
#include "lz48.h"
#include "asm.h"
#include "system_port.h"

//-----------------------------------------------------------------------------
// Unpack LZ48 compressed data to VRAM ("standard" version whatever LZ48_MODE)
UNPACK_VRAM_DEFINE(LZ48)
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
		call vram_decrunch
		jp UnpackVRAM_End
	vram_decrunch:
		ld bc,1
		call UnpackVRAM_Write
	vram_nextsequence:
		ld a,(hl)
		inc hl
		// ld		ixl, a
		ld iyl,a
		and 0xF0
		jr z,vram_lzunpack	// no litteral bytes
		rrca
		rrca
		rrca
		rrca
		ld c,a
		cp 15	// more bytes for length?
		jr nz,vram_copyliteral
	vram_getadditionallength:
		ld a,(hl)
		inc hl
		inc a
		jr nz,vram_lengthnext
		inc b
		dec bc
		jr vram_getadditionallength
	vram_lengthnext:
		dec a
		add a,c
		ld c,a
		ld a,b
		adc a,0
		ld b,a	// bc=length
	vram_copyliteral:
		call UnpackVRAM_Write
	vram_lzunpack:
		// ld		a, lx
		ld a,iyl
		and 0x0F
		add 3
		ld c,a
		cp 18	// more bytes for length?
		jr nz,vram_readoffset
	vram_getadditionallengthbis:
		ld a,(hl)
		inc hl
		inc a
		jr nz,vram_lengthnextbis
		inc b
		dec bc
		jr vram_getadditionallengthbis
	vram_lengthnextbis:
		dec a
		add a,c
		ld c,a
		ld a,b
		adc a,0
		ld b,a	// bc=length
	vram_readoffset:
		// read encoded offset
		ld a,(hl)
		inc a
		ret z	// LZ48 end with zero offset
		inc hl
		push hl
		ld l,a
		ld a,e
		sub l
		ld l,a
		ld a,d
		sbc a,0
		ld h,a
		// source=dest-copyoffset
	vram_copykey:
		call UnpackVRAM_Copy
		pop hl
		jr vram_nextsequence
	__endasm;
}
