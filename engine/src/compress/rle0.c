// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// RLE0 unpacker
//─────────────────────────────────────────────────────────────────────────────
#include "rle0.h"
#include "asm.h"
#include "system_port.h"

//-----------------------------------------------------------------------------
// Unpack RLE0 compressed data to a RAM buffer
__NAKED void RLE0_UnpackToRAM(const void* source, void* dest)
{
	// source: (SP+2), dest: (SP+4)
	__asm
		ld iy,0
		add iy,sp
		ld l,(iy+2)
		ld h,(iy+3)	// source
		ld e,(iy+4)
		ld d,(iy+5)	// dest
	rle0_ram_loop:
		ld a,(hl)
		inc hl
		or a
		ret z
		jp p,rle0_ram_raw
		and 0x7F
		ld b,a
		xor a
	rle0_ram_zero:
		ld (de),a
		inc de
		djnz rle0_ram_zero
		jr rle0_ram_loop
	rle0_ram_raw:
		ld c,a
		ld b,0
		ldir
		jr rle0_ram_loop
	__endasm;
}
