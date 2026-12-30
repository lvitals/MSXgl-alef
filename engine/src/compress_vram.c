// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// RLEp unpacker to VRAM
//  A file of its own: only the programs that call it have it
//─────────────────────────────────────────────────────────────────────────────
#include "compress.h"
#include "asm.h"
#include "system_port.h"

#if (COMPRESS_USE_RLEP && !(COMPRESS_USE_RLEP_FIXSIZE))
//-----------------------------------------------------------------------------
// Unpack RLEp compressed data to VRAM
UNPACK_VRAM_DEFINE(RLEp)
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
		// The default value is on the stack
#if (COMPRESS_USE_RLEP_DEFAULT)
		ld a,(hl)
		inc hl
#else
		xor a
#endif
		push af
	rlep_vram_loop:
		ld a,(hl)
		or a
		jr z,rlep_vram_end
		inc hl
		ld b,a
		and 0x3F
		inc a
		ld c,a	// C = count
		bit 7,b
		jr nz,rlep_vram_type23
		bit 6,b
		ld b,c
		jr nz,rlep_vram_type1
		// Type 0: default value
		pop af
		push af
		call UnpackVRAM_Fill
		jr rlep_vram_loop
		// Type 1: same byte
	rlep_vram_type1:
		ld a,(hl)
		inc hl
		call UnpackVRAM_Fill
		jr rlep_vram_loop
	rlep_vram_type23:
		bit 6,b
		jr z,rlep_vram_type2
		// Type 3: uncompressed data
		ld b,0
		call UnpackVRAM_Write
		jr rlep_vram_loop
	rlep_vram_type2:
#if (COMPRESS_USE_RLEP_MASK)
		// Type 2: 6 bytes from 2 values
		ld a,b
		add a,a
		add a,a
		ld c,a	// Mask, the first bit in the bit 7
		ld b,6
	rlep_vram_mask:
		ld a,(hl)
		sla c
		jr nc,rlep_vram_put
		inc hl
		ld a,(hl)
		dec hl
	rlep_vram_put:
		out (P_VDP_DATA),a
		inc e
		call z,UnpackVRAM_Page
		djnz rlep_vram_mask
#else
		// Type 2: same 2 bytes
		ld b,c
	rlep_vram_pair:
		ld a,(hl)
		out (P_VDP_DATA),a
		inc e
		call z,UnpackVRAM_Page
		inc hl
		ld a,(hl)
		out (P_VDP_DATA),a
		inc e
		call z,UnpackVRAM_Page
		dec hl
		djnz rlep_vram_pair
#endif
		inc hl
		inc hl
		jr rlep_vram_loop
	rlep_vram_end:
		pop af
		jp UnpackVRAM_End
	__endasm;
}
#endif
