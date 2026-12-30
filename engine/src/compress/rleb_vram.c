// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// RLEb unpacker to VRAM
//  A file of its own: only the programs that call it have it
//─────────────────────────────────────────────────────────────────────────────
#include "rleb.h"
#include "asm.h"
#include "system_port.h"

//-----------------------------------------------------------------------------
// Unpack RLEb compressed data to VRAM
UNPACK_VRAM_DEFINE(RLEb)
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
		ld bc,1	// C = bits of the byte, after a 1 that marks its end
		ld iyl,b	// IYL = the 8 bits of the run: 0 or 0xFF
	rleb_vram_loop:
		ld a,(hl)
		inc hl
		or a
		jr nz,rleb_vram_run
		or (hl)
		jp z,UnpackVRAM_End	// 0, 0: end
		jr rleb_vram_next	// Empty run
	rleb_vram_run:
		ld b,a
	rleb_vram_bits:
		ld a,c
		dec a
		jr nz,rleb_vram_bit
		ld a,b
		sub 8
		jr c,rleb_vram_bit
		ld b,a	// A whole byte
		ld a,iyl
		out (P_VDP_DATA),a
		inc e
		call z,UnpackVRAM_Page
		inc b
		djnz rleb_vram_bits
		jr rleb_vram_next
	rleb_vram_bit:
		ld a,iyl
		rlca
		rl c
		jr nc,rleb_vram_count
		ld a,c
		out (P_VDP_DATA),a
		inc e
		call z,UnpackVRAM_Page
		ld c,1
	rleb_vram_count:
		djnz rleb_vram_bits
	rleb_vram_next:
		ld a,iyl
		cpl
		ld iyl,a
		jr rleb_vram_loop
	__endasm;
}
