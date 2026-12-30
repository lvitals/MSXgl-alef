// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// RLE8 unpacker
//─────────────────────────────────────────────────────────────────────────────
#include "rle8.h"
#include "asm.h"
#include "system_port.h"

//-----------------------------------------------------------------------------
// Unpack RLE8 compressed data to a RAM buffer
__NAKED void RLE8_UnpackToRAM(const void* source, void* dest)
{
	// source: (SP+2), dest: (SP+4)
	__asm
		ld iy,0
		add iy,sp
		ld l,(iy+2)
		ld h,(iy+3)	// source
		ld e,(iy+4)
		ld d,(iy+5)	// dest
	rle8_ram_loop:
		ld a,(hl)
		inc hl
		or a
		ret z
		ld b,a
		ld a,(hl)
		inc hl
	rle8_ram_fill:
		ld (de),a
		inc de
		djnz rle8_ram_fill
		jr rle8_ram_loop
	__endasm;
}
