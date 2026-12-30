// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// RLE8 unpacker to VRAM
//  A file of its own: only the programs that call it have it
//─────────────────────────────────────────────────────────────────────────────
#include "rle8.h"
#include "asm.h"
#include "system_port.h"

//-----------------------------------------------------------------------------
// Unpack RLE8 compressed data to VRAM
UNPACK_VRAM_DEFINE(RLE8)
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
	rle8_vram_loop:
		ld a,(hl)
		inc hl
		or a
		jp z,UnpackVRAM_End
		ld b,a
		ld a,(hl)
		inc hl
		call UnpackVRAM_Fill
		jr rle8_vram_loop
	__endasm;
}
