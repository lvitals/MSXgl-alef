// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// RLEb unpacker
//─────────────────────────────────────────────────────────────────────────────
#include "rleb.h"
#include "asm.h"
#include "system_port.h"

//-----------------------------------------------------------------------------
// Unpack RLEb compressed data to a RAM buffer
__NAKED void RLEb_UnpackToRAM(const void* source, void* dest)
{
	// source: (SP+2), dest: (SP+4)
	__asm
		ld iy,0
		add iy,sp
		ld l,(iy+2)
		ld h,(iy+3)	// source
		ld e,(iy+4)
		ld d,(iy+5)	// dest
		ld bc,1	// C = bits of the byte, after a 1 that marks its end
		ld iyl,b	// IYL = the 8 bits of the run: 0 or 0xFF
	rleb_ram_loop:
		ld a,(hl)
		inc hl
		or a
		jr nz,rleb_ram_run
		or (hl)
		ret z	// 0, 0: end
		jr rleb_ram_next	// Empty run
	rleb_ram_run:
		ld b,a
	rleb_ram_bits:
		ld a,c
		dec a
		jr nz,rleb_ram_bit
		ld a,b
		sub 8
		jr c,rleb_ram_bit
		ld b,a	// A whole byte
		ld a,iyl
		ld (de),a
		inc de
		inc b
		djnz rleb_ram_bits
		jr rleb_ram_next
	rleb_ram_bit:
		ld a,iyl
		rlca
		rl c
		jr nc,rleb_ram_count
		ld a,c
		ld (de),a
		inc de
		ld c,1
	rleb_ram_count:
		djnz rleb_ram_bits
	rleb_ram_next:
		ld a,iyl
		cpl
		ld iyl,a
		jr rleb_ram_loop
	__endasm;
}
