// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// Common part of the unpackers to VRAM
//
// Assembler routines, called by the unpackers. All of them keep IX, IY and
// BC', DE', HL'. Between two calls DE is the destination (16 bits; its bit 16 is
// in g_UnpackVRAM_Bank) and the VDP is ready to write there: an unpacker can
// write one byte itself with "out (P_VDP_DATA),a", "inc e" and
// "call z,UnpackVRAM_Page".
//
// The address is set again at each 16 KB, instead of relying on the VDP: it does
// not go to the next 16 KB by itself in the text modes and SCREEN 1 to 4.
//─────────────────────────────────────────────────────────────────────────────
#include "unpack_vram.h"
#include "asm.h"
#include "system_port.h"
#include "vdp.h"

// Disable interruption mode
#if (COMPRESS_DI_MODE == COMPRESS_DI_FULL)
	#define UNPACK_DI_FULL		di
	#define UNPACK_EI_FULL		ei
	#define UNPACK_DI_LOOP
	#define UNPACK_EI_LOOP
#elif (COMPRESS_DI_MODE == COMPRESS_DI_LOOP)
	#define UNPACK_DI_FULL
	#define UNPACK_EI_FULL
	#define UNPACK_DI_LOOP		di
	#define UNPACK_EI_LOOP		ei
#else // if (COMPRESS_DI_MODE == COMPRESS_DI_NONE)
	#define UNPACK_DI_FULL
	#define UNPACK_EI_FULL
	#define UNPACK_DI_LOOP
	#define UNPACK_EI_LOOP
#endif

// Waits between two accesses, to get at least 29 cc
#if (COMPRESS_WRITE_MODE == COMPRESS_WRITE_SAFE)
	#define UNPACK_WAIT_5		nop
	#define UNPACK_WAIT_8		or 0
#else // if (COMPRESS_WRITE_MODE == COMPRESS_WRITE_QUICK)
	#define UNPACK_WAIT_5
	#define UNPACK_WAIT_8
#endif

#if (UNPACK_VRAM_128K)
u8  g_UnpackVRAM_Bank;	// First 16 KB bank of the destination 64 KB (0 or 4)
u16 g_UnpackVRAM_Rest;	// What is left of a copy after the current part
u8  g_UnpackVRAM_Dest;	// 16 KB bank of the destination of a copy...
u8  g_UnpackVRAM_Src;	// ...and of its source
#endif

//-----------------------------------------------------------------------------
// Start to unpack
// In: DE = destination, C = its bit 16. Changes: AF, C
__NAKED void UnpackVRAM_Begin()
{
	__asm
		UNPACK_DI_FULL
#if (UNPACK_VRAM_128K)
		ld a,c
		add a,a
		add a,a
		ld (g_UnpackVRAM_Bank),a
#endif
		jp UnpackVRAM_Address
	__endasm;
}

//-----------------------------------------------------------------------------
// End, to be jumped to
__NAKED void UnpackVRAM_End()
{
	__asm
		UNPACK_EI_FULL
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Prepare the VDP to write at the destination
// In: DE = destination. Changes: AF
__NAKED void UnpackVRAM_Address()
{
	__asm
#if (UNPACK_VRAM_128K)
		push bc
		ld a,(g_UnpackVRAM_Bank)
		ld b,a
		ld a,d
		rlca
		rlca
		and 0x03
		or b
		pop bc
		UNPACK_DI_LOOP
		out (P_VDP_REG),a
		ld a,+VDP_REG(14)
		out (P_VDP_REG),a
#else
		UNPACK_DI_LOOP
#endif
		ld a,e
		out (P_VDP_ADDR),a
		ld a,d
		and 0x3F
		or +F_VDP_WRIT
		UNPACK_EI_LOOP
		out (P_VDP_ADDR),a
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// To be called when "inc e" gives 0
// In: DE = destination. Changes: D, F
__NAKED void UnpackVRAM_Page()
{
	__asm
		inc d
#if (UNPACK_VRAM_128K)
		push af
		ld a,d
		and 0x3F
		call z,UnpackVRAM_NextBank
		pop af
#endif
		ret
	__endasm;
}

#if (UNPACK_VRAM_128K)
//-----------------------------------------------------------------------------
// To be called when the destination gets to another 16 KB bank
// In: DE = destination. Changes: AF
__NAKED void UnpackVRAM_NextBank()
{
	__asm
		ld a,d
		or a
		jp nz,UnpackVRAM_Address
		ld a,(g_UnpackVRAM_Bank)	// The next 64 KB
		add a,4
		ld (g_UnpackVRAM_Bank),a
		jp UnpackVRAM_Address
	__endasm;
}
#endif

//-----------------------------------------------------------------------------
// Write a value
// In: A = value, B = count (0 for 256), DE = destination. Changes: B, DE, F
__NAKED void UnpackVRAM_Fill()
{
	__asm
		out (P_VDP_DATA),a	// 12 cc
		inc e	// 5 cc
		call z,UnpackVRAM_Page	// 11 cc
		djnz UnpackVRAM_Fill	// 14 cc
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Write data from the RAM
// In: HL = source, BC = count (not 0), DE = destination
// Out: HL and DE after the data, BC = 0. Changes: F
__NAKED void UnpackVRAM_Write()
{
	__asm
		push af
	write_part:
#if (UNPACK_VRAM_128K)
		push hl
		ld a,d
		and 0x3F
		ld h,a
		ld l,e
		add hl,bc	// End of the data in the 16 KB bank
		jr c,write_split
		ld a,h
		cp 0x40
		jr c,write_all
	write_split:
		ld a,h	// Write up to the end of the bank, then the rest
		sub 0x40
		ld h,a
		ld a,c
		sub l
		ld c,a
		ld a,b
		sbc a,h
		ld b,a
		ex (sp),hl
		call write_run
		call UnpackVRAM_NextBank
		pop bc
		ld a,b
		or c
		jr nz,write_part
		pop af
		ret
	write_all:
		pop hl
#endif
		call write_run
		pop af
		ret
	write_run:
		ex de,hl
		add hl,bc
		ex de,hl
		ld a,c	// B = low count, A = blocks of 256 (the first may be partial)
		dec bc
		inc b
		ld c,b
		ld b,a
		ld a,c
		ld c,+P_VDP_DATA
	write_loop:
		outi	// 18 cc
		jp nz,write_loop	// 11 cc
		dec a
		jp nz,write_loop
		ld c,a
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Copy data already in the VRAM, one byte at a time: the areas may overlap
// In: HL = source (16 bits, before the destination), DE = destination, BC = count (not 0)
// Out: DE after the data, BC = 0. Changes: F, AF', HL
__NAKED void UnpackVRAM_Copy()
{
	__asm
		push af
#if (UNPACK_VRAM_128K)
		// The usual case: a short copy that stays in one bank
		ld a,b
		or a
		jr nz,copy_part
		ld a,d
		xor h
		and 0xC0
		jr nz,copy_part
		ld a,d
		and 0x3F
		cp 0x3F
		jr z,copy_part
		ld a,h
		and 0x3F
		cp 0x3F
		jr z,copy_part
		call copy_bank
		pop af
		ret
		// Otherwise, stop where the source or the destination changes of bank
	copy_part:
		push hl
		push de
		push bc
		ld a,h
		and 0x3F
		ld h,a
		ld a,d
		and 0x3F
		ld d,a
		or a
		sbc hl,de
		add hl,de
		jr nc,copy_max
		ex de,hl
	copy_max:
		ex de,hl	// DE = the nearest to the end of its bank
		ld hl,0x4000
		or a
		sbc hl,de
		pop bc
		or a
		sbc hl,bc
		add hl,bc
		jr c,copy_limit
		ld h,b
		ld l,c
	copy_limit:	// HL = size of this part
		ld a,c
		sub l
		ld c,a
		ld a,b
		sbc a,h
		ld b,a
		ld (g_UnpackVRAM_Rest),bc
		pop de
		ex (sp),hl
		// The banks
		ld a,(g_UnpackVRAM_Bank)
		ld b,a
		ld a,d
		rlca
		rlca
		and 0x03
		or b
		ld c,a
		ld a,h
		rlca
		rlca
		and 0x03
		or b
		ld b,a
		ld a,e	// The source is before the destination: if its low address
		sub l	// is above, it is in the previous 64 KB
		ld a,d
		sbc a,h
		ld a,b
		jr nc,copy_banks
		sub 4
	copy_banks:
		ld (g_UnpackVRAM_Src),a
		cp c
		ld a,c
		ld (g_UnpackVRAM_Dest),a
		pop bc
		jr nz,copy_slow
		// A read is one byte ahead: near the end of the bank it can make the VDP
		// go to the next one (R#14 + 1), so R#14 must be set for each byte
		push hl
		add hl,bc
		dec hl
		ld a,h
		pop hl
		and 0x3F
		cp 0x3F
		jr z,copy_slow
		call copy_bank
		jr copy_next
	copy_slow:
		call copy_two_banks
	copy_next:
		ld a,e
		or a
		jr nz,copy_rest
		ld a,d
		and 0x3F
		call z,UnpackVRAM_NextBank
	copy_rest:
		ld bc,(g_UnpackVRAM_Rest)
		ld a,b
		or c
		jr nz,copy_part
#else
		call copy_bank
#endif
		pop af
		ret
		// Copy inside a bank, already selected
	copy_bank:
		ld a,l
		UNPACK_DI_LOOP
		out (P_VDP_ADDR),a
		ld a,h
		and 0x3F
		UNPACK_WAIT_5
		out (P_VDP_ADDR),a
		UNPACK_WAIT_5
		UNPACK_WAIT_5
		UNPACK_WAIT_8
		in a,(P_VDP_DATA)
		ex af,af
		ld a,e
		UNPACK_WAIT_8
		out (P_VDP_ADDR),a
		ld a,d
		and 0x3F
		or +F_VDP_WRIT
		out (P_VDP_ADDR),a
		ex af,af
		UNPACK_WAIT_5
		UNPACK_WAIT_8
		UNPACK_EI_LOOP
		out (P_VDP_DATA),a
		inc de
		cpi	// HL + 1, BC - 1
		jp pe,copy_bank
		ret
#if (UNPACK_VRAM_128K)
		// Copy from a bank to another, or at the end of a bank
	copy_two_banks:
		ld a,(g_UnpackVRAM_Src)
		UNPACK_DI_LOOP
		out (P_VDP_REG),a
		ld a,+VDP_REG(14)
		out (P_VDP_REG),a
		ld a,l
		out (P_VDP_ADDR),a
		ld a,h
		and 0x3F
		out (P_VDP_ADDR),a
		UNPACK_WAIT_5
		UNPACK_WAIT_5
		UNPACK_WAIT_8
		in a,(P_VDP_DATA)
		ex af,af
		ld a,(g_UnpackVRAM_Dest)
		out (P_VDP_REG),a
		ld a,+VDP_REG(14)
		out (P_VDP_REG),a
		ld a,e
		out (P_VDP_ADDR),a
		ld a,d
		and 0x3F
		or +F_VDP_WRIT
		out (P_VDP_ADDR),a
		ex af,af
		UNPACK_WAIT_5
		UNPACK_WAIT_8
		UNPACK_EI_LOOP
		out (P_VDP_DATA),a
		inc de
		cpi
		jp pe,copy_two_banks
		ret
#endif
	__endasm;
}
