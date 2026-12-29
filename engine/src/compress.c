// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
#include "core.h"
#include "compress.h"
#include "memory.h"
#include "asm.h"
#include "system_port.h"

//=============================================================================
// RLEp
//=============================================================================
#if (COMPRESS_USE_RLEP)

//-----------------------------------------------------------------------------
// RLEp Chunk Header
//-----------------------------------------------------------------------------
//	7	6	5	4	3	2	1	0
//	T1	T0	C5	C4	C3	C2	C1	C0	
//	│	│	└───┴───┴───┴───┴───┴── Count (0-63). Must be increment to get the right value.
//	└───┴────────────────────────── Type (0-3). 
//									0: A sequence of zeros.
//									1: A sequence of a given 1 byte (provided after the header).
//									2: A sequence of a given 2 bytes (provided after the header).
//									   With COMPRESS_USE_RLEP_MASK: 6 bytes from 2 given ones; from bit 5 to bit 0, each
//									   bit of the count selects the first (0) or the second (1).
//									3: A sequence of uncompressed data (provided after the header).

//-----------------------------------------------------------------------------
/// Unpack RLEp compressed data to memory
u16 RLEp_UnpackToRAM(const u8* src, u8* dst RLEP_FIXSIZE_PARAM)
{
	RLEP_DEFAULT_SET
	
	u16 start = (u16)dst; 
	
	RLEP_FIXSIZE_WHILE
	{
		// Unpack chunk header
		u8 type = *src >> 6;
		u8 count = (*src & 0x3F) + 1;
		
		src++;
		if (type == 0) // Chunk of zeros
		{
			Mem_Set(RLEP_DEFAULT_GET, dst, count);
		}
		else if (type == 1) // Chunk of same byte
		{
			Mem_Set(*src, dst, count);
			src++;
		}
		#if (COMPRESS_USE_RLEP_MASK)
		else if (type == 2) // Chunk of 6 bytes from 2 values
		{
			u8 mask = (count - 1) << 2;
			for (count = 0; count < 6; ++count)
			{
				dst[count] = src[mask >> 7];
				mask <<= 1;
			}
			src += 2;
		}
		#else
		else if (type == 2) // Chunk of same 2 bytes
		{
			count <<= 1;
			for (u8 i = 0; i < count; ++i)
				dst[i] = src[i & 0x1];
			src += 2;
		}
		#endif
		else // type == 3 // Chunk of uncompressed data
		{
			Mem_Copy(src, dst, count);
			src += count;
		}
		dst += count;
	}
	return ((u16)dst - start);
}

#if !(COMPRESS_USE_RLEP_FIXSIZE)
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
#endif // !(COMPRESS_USE_RLEP_FIXSIZE)

#endif // (COMPRESS_USE_RLEP)
