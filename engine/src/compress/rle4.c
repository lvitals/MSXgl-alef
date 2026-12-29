// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// RLE4 unpacker
//─────────────────────────────────────────────────────────────────────────────
#include "rle4.h"
#include "asm.h"
#include "system_port.h"

//-----------------------------------------------------------------------------
// Unpack RLE4 compressed data to a RAM buffer
__NAKED void RLE4_UnpackToRAM(const void* source, void* dest)
{
	// source: (SP+2), dest: (SP+4)
	__asm
		ld iy,0
		add iy,sp
		ld l,(iy+2)
		ld h,(iy+3)	// source
		ld e,(iy+4)
		ld d,(iy+5)	// dest
		// C = pending high value, with the bit 0 set (0: none)
		ld c,0
	rle4_ram_loop:
		ld a,(hl)
		inc hl
		or a
		ret z
		push hl
		ld b,a
		and 0x0F
		ld l,a	// L = value
		ld a,b
		rrca
		rrca
		rrca
		rrca
		ld b,a
		and 0xF0
		ld h,a	// H = value in the high part
		ld a,b
		and 0x0F
		ld b,a	// B = count
	rle4_ram_next:
		bit 0,c
		jr nz,rle4_ram_low
		dec b
		jr z,rle4_ram_high
		ld a,h	// Two values
		or l
		ld (de),a
		inc de
		djnz rle4_ram_next
		jr rle4_ram_end
	rle4_ram_high:
		ld a,h
		inc a
		ld c,a
		jr rle4_ram_end
	rle4_ram_low:
		ld a,c
		and 0xF0
		or l
		ld (de),a
		inc de
		ld c,0
		djnz rle4_ram_next
	rle4_ram_end:
		pop hl
		jr rle4_ram_loop
	__endasm;
}

//-----------------------------------------------------------------------------
// Unpack RLE4 compressed data to VRAM
UNPACK_VRAM_DEFINE(RLE4)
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
		// C = pending high value, with the bit 0 set (0: none)
		ld c,0
	rle4_vram_loop:
		ld a,(hl)
		inc hl
		or a
		jp z,UnpackVRAM_End
		push hl
		ld b,a
		and 0x0F
		ld l,a	// L = value
		ld a,b
		rrca
		rrca
		rrca
		rrca
		ld b,a
		and 0xF0
		ld h,a	// H = value in the high part
		ld a,b
		and 0x0F
		ld b,a	// B = count
	rle4_vram_next:
		bit 0,c
		jr nz,rle4_vram_low
		dec b
		jr z,rle4_vram_high
		ld a,h	// Two values
		or l
		out (P_VDP_DATA),a
		inc e
		call z,UnpackVRAM_Page
		djnz rle4_vram_next
		jr rle4_vram_end
	rle4_vram_high:
		ld a,h
		inc a
		ld c,a
		jr rle4_vram_end
	rle4_vram_low:
		ld a,c
		and 0xF0
		or l
		out (P_VDP_DATA),a
		inc e
		call z,UnpackVRAM_Page
		ld c,0
		djnz rle4_vram_next
	rle4_vram_end:
		pop hl
		jr rle4_vram_loop
	__endasm;
}
