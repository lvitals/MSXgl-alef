// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄ ▄      ▄▄  ▄▄  
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██▀█ ▄▀██ ██▀ ██▄ 
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ██ █ ▀▄██ ▀█▄ ██ █
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘ 
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// Quick math functions
//
// References:
// - http://map.grauw.nl/sources/external/z80bits.html#4
// - http://z80-heaven.wikidot.com/math
// - http://z80-heaven.wikidot.com/advanced-math
// - https://wikiti.brandonw.net/index.php?title=Category:Z80_Routines:Math
// - https://www.chilliant.com/z80shift.html
//─────────────────────────────────────────────────────────────────────────────
#include "core.h"
#include "math.h"

// The routines follow the alefc ABI: arguments on the stack (SP+2, SP+4...),
// result in HL (8-bit results zero or sign extended).

//-----------------------------------------------------------------------------
// DIVISION
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// 8-bits fast 10 times division 
__NAKED i8 Math_Div10(i8 val)
{
	// val: (SP+2)
	__asm
		ld hl,2
		add hl,sp
		ld l,(hl)
		ld d,0
		ld h,d
		ld e,l
		add hl,hl
		add hl,de
		add hl,hl
		add hl,hl
		add hl,de
		add hl,hl
		ld l,h
		ld a,l
		add a,a
		sbc a,a
		ld h,a	// sign extended
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// 16-bits fast 10 times division 
__NAKED i16 Math_Div10_16b(i16 val)
{
	// val: (SP+2)
	__asm
		pop de
		pop hl	// HL=val
		push hl
		push de
		ld bc,0x0D0A
		xor a
		add hl,hl
		rla
		add hl,hl
		rla
		add hl,hl
		rla
	1:
		add hl,hl
		rla
		cp c
		jr c,2f
		sub c
		inc l
	2:
		djnz 1b
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// MODULO
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// 18-bits fast modulo-10 
// Inputs:		A	8-bit unsigned integer
// Outputs:		A	HL mod 10
//				Z	Flag is set if divisible by 10
// 20 bytes, 83 cycles
__NAKED u8 Math_Mod10(u8 val)
{
	// val: (SP+2)
	__asm
		ld hl,2
		add hl,sp
		ld a,(hl)
		ld h,a	// add nibbles
		rrca
		rrca
		rrca
		rrca
		add a,h
		adc a,0	// n mod 15 (+1) in both nibbles
		daa
		ld l,a
		sub h	// test if quotient is even or odd
		rra
		sbc a,a
		and 5
		add a,l
		daa
		and 0x0F
		ld l,a
		ld h,0
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// 16-bits fast modulo-10 
// Inputs:		HL	16-bit unsigned integer
// Outputs:		A	HL mod 10
//				Z	Flag is set if divisible by 10
// 24 bytes,  98cc
__NAKED u8 Math_Mod10_16b(u16 val)
{
	// val: (SP+2)
	__asm
		pop de
		pop hl	// HL=val
		push hl
		push de
		ld a,h	// add bytes
		add a,l
		adc a,0	// n mod 255 (+1)
		ld h,a	// add nibbles
		rrca
		rrca
		rrca
		rrca
		add a,h
		adc a,0	// n mod 15 (+1) in both nibbles
		daa
		ld h,a
		sub l	// test if quotient is even or odd
		rra
		sbc a,a
		and 5
		add a,h
		daa
		and 0x0F
		ld l,a
		ld h,0
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// BITS OPERATION
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// 8-bits fast bits flip 
// Inputs:		A		8-bits value
// Outputs:		A		Bits flipped value
// Changes:		B
// Author:		John Metcalf (http://www.retroprogramming.com/2014/01/fast-z80-bit-reversal.html)
__asm
	.text
math_flip_a:
	// reverse bits in A
	// 17 bytes / 66 cycles
	ld b,a	// a = 76543210
	rlca
	rlca	// a = 54321076
	xor b
	and 0xAA
	xor b	// a = 56341270
	ld b,a
	rlca
	rlca
	rlca	// a = 41270563
	rrc b	// b = 05634127
	xor b
	and 0x66
	xor b	// a = 01234567
	ret
__endasm;

//-----------------------------------------------------------------------------
// 8-bits fast bits flip
__NAKED u8 Math_Flip(u8 val)
{
	// val: (SP+2)
	__asm
		ld hl,2
		add hl,sp
		ld a,(hl)
		call math_flip_a
		ld l,a
		ld h,0
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// 16-bits bits flip 
__NAKED u16 Math_Flip_16b(u16 val)
{
	// val: (SP+2)
	__asm
		pop de
		pop hl	// HL=val
		push hl
		push de
		ld a,h
		call math_flip_a	// flip high bits
		ld e,a
		ld a,l
		call math_flip_a	// flip low bits
		ld h,a	// flip high/low
		ld l,e
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Get the negative (additive inverse) of a 16-bit register
__NAKED i16 Math_Negative16(i16 val)
{
	// val: (SP+2)
	__asm
		pop de
		pop hl	// HL=val
		push hl
		push de
		xor a
		sub l
		ld l,a
		sbc a,a
		sub h
		ld h,a
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Swap MSB and LSB bytes
__NAKED u16 Math_Swap(u16 val)
{
	// val: (SP+2)
	__asm
		ld hl,2
		add hl,sp
		ld a,(hl)
		inc hl
		ld l,(hl)
		ld h,a
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// SIGNED DIVISION
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// Divide a signed 8-bits integer by 2, 4, 8, 16, 32 or 64 using right shift
// val: (SP+2); B = number of shifts
__asm
	.text
	.globl Math_SignedDiv64, Math_SignedDiv32, Math_SignedDiv16
	.globl Math_SignedDiv8, Math_SignedDiv4, Math_SignedDiv2
Math_SignedDiv64:
	ld b,6
	jr math_signed_div
Math_SignedDiv32:
	ld b,5
	jr math_signed_div
Math_SignedDiv16:
	ld b,4
	jr math_signed_div
Math_SignedDiv8:
	ld b,3
	jr math_signed_div
Math_SignedDiv4:
	ld b,2
	jr math_signed_div
Math_SignedDiv2:
	ld b,1
math_signed_div:
	ld hl,2
	add hl,sp
	ld a,(hl)
1:
	sra a
	djnz 1b
	jp p,2f	// Positive
	inc a	// Overwise, add 1 to get proper negative value
2:
	ld l,a
	add a,a
	sbc a,a
	ld h,a	// sign extended
	ret
__endasm;


//=============================================================================
// RANDOM
//=============================================================================


//-----------------------------------------------------------------------------
// 7-bits R register value
//-----------------------------------------------------------------------------
#if (RANDOM_8_METHOD == RANDOM_8_REGISTER)

//-----------------------------------------------------------------------------
// Initialize random generator seed
void Math_SetRandomSeed8(u8 seed) { seed; }

//-----------------------------------------------------------------------------
// Generates 8-bit pseudorandom numbers
__NAKED u8 Math_GetRandom8()
{
	__asm
		ld a,r
		ld l,a
		ld h,0
		ret
	__endasm;
}


//-----------------------------------------------------------------------------
// 7-bits R register value
//-----------------------------------------------------------------------------
#elif (RANDOM_8_METHOD == RANDOM_8_RACC)

u8 g_RandomSeed8 = 0;

//-----------------------------------------------------------------------------
// Initialize random generator seed
void Math_SetRandomSeed8(u8 seed) { g_RandomSeed8 = seed; }

//-----------------------------------------------------------------------------
// Generates 8-bit pseudorandom numbers
__NAKED u8 Math_GetRandom8()
{
	__asm
#if (1)
		ld a,(g_RandomSeed8)
		ld b,a
		ld a,r
		xor b
		ld (g_RandomSeed8),a
#else // Alternative version from ARTRAG (https://www.msx.org/forum/development/msx-development/example-random-number-generator?page=1)
		ld a,r
		ld b,a
		ld a,(g_RandomSeed8)
		xor b
		ld (g_RandomSeed8),a
#endif
		ld l,a
		ld h,0
		ret
	__endasm;
}


//-----------------------------------------------------------------------------
// 8-bits Ion Random
//-----------------------------------------------------------------------------
#elif (RANDOM_8_METHOD == RANDOM_8_ION)

u16 g_RandomSeed8 = 1;

//-----------------------------------------------------------------------------
// Initialize random generator seed
void Math_SetRandomSeed8(u8 seed) { g_RandomSeed8 = (u16)seed; }

//-----------------------------------------------------------------------------
// Generates 8-bit pseudorandom numbers
// Ion Random by Joe Wingbermuehle (https://wikiti.brandonw.net/index.php?title=Z80_Routines:Math:Random)
__NAKED u8 Math_GetRandom8()
{
	__asm
#if (0)
		ld hl,(g_RandomSeed8)
		ld a,r
		ld d,a
		ld e,(hl)
		add hl,de
		add a,l
		xor h
		ld (g_RandomSeed8),hl
#else // Alternative version (better distribution but a little bit slower)
		ld hl,(g_RandomSeed8)
		ld a,r
		ld d,a
		ld e,a
		add hl,de
		xor l
		add a,a
		xor h
		ld l,a
		ld (g_RandomSeed8),hl
#endif
		ld l,a
		ld h,0
		ret
	__endasm;
}


//-----------------------------------------------------------------------------
// 8-bits Memory Peek
//-----------------------------------------------------------------------------
#elif (RANDOM_8_METHOD == RANDOM_8_MEMORY)

u8 g_RandomSeed8 = 0;

//-----------------------------------------------------------------------------
// Initialize random generator seed
void Math_SetRandomSeed8(u8 seed) { g_RandomSeed8 = seed; }

//-----------------------------------------------------------------------------
// Generates 8-bit pseudorandom numbers
// Peek value from address
__NAKED u8 Math_GetRandom8()
{
	__asm
		ld a,(g_RandomSeed8)
		ld l,a	// Put seed in L
		ld a,r
		ld h,a	// Put R register in H (R is 7-bits counter so upper address is 0x7Fxx
		ld (g_RandomSeed8),a
		ld a,(hl)	// Get byte at HL random address
		ld l,a
		ld h,0
		ret
	__endasm;
}

#endif

//-----------------------------------------------------------------------------
// 16-bits Linear congruential generator
//-----------------------------------------------------------------------------
#if (RANDOM_16_METHOD == RANDOM_16_LINEAR)

u16 g_RandomSeed16 = 0;

//-----------------------------------------------------------------------------
// Initialize random generator seed
void Math_SetRandomSeed16(u16 seed) { g_RandomSeed16 = seed; }

//-----------------------------------------------------------------------------
// Generates 16-bit pseudorandom numbers with a period of 65535
// Linear congruential generator
u16 Math_GetRandom16()
{
	u16 ret = (g_RandomSeed16 * RANDOM_16_LINEAR_A) + RANDOM_16_LINEAR_C;
	g_RandomSeed16 = ret;
	return ret;
}

//-----------------------------------------------------------------------------
// 16-bit xorshift pseudorandom number generator
//-----------------------------------------------------------------------------
#elif (RANDOM_16_METHOD == RANDOM_16_XORSHIFT)

u16 g_RandomSeed16 = 1;

//-----------------------------------------------------------------------------
// Initialize random generator seed
void Math_SetRandomSeed16(u16 seed)
{
	if (seed)
		g_RandomSeed16 = seed;
	else
		g_RandomSeed16 = 0x7FFF;
}

//-----------------------------------------------------------------------------
// Generates 16-bit pseudorandom numbers
// 16-bit xorshift pseudorandom number generator by John Metcalf (https://wikiti.brandonw.net/index.php?title=Z80_Routines:Math:Random)
// Outputs:		HL	Pseudorandom number
// Using the xor-shift method:
//	hl ^= hl << 7
//	hl ^= hl >> 9
//	hl ^= hl << 8
// Some alternative shift triplets which also perform well are:
//	{6, 7, 13}; {7, 9, 13}; {9, 7, 13}.
// 20 bytes, 86 cycles
__NAKED u16 Math_GetRandom16()
{
	__asm
		ld hl,(g_RandomSeed16)
		ld a,h
		rra
		ld a,l
		rra
		xor h
		ld h,a
		ld a,l
		rra
		ld a,h
		rra
		xor l
		ld l,a
		xor h
		ld h,a
		ld (g_RandomSeed16),hl
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// 16-bits Combined LFSR/LCG
//-----------------------------------------------------------------------------
#elif (RANDOM_16_METHOD == RANDOM_16_LFSR_LCG)

u16 g_RandomSeed16_1 = 1;
u16 g_RandomSeed16_2 = 2;

//-----------------------------------------------------------------------------
// Initialize random generator seed
void Math_SetRandomSeed16(u16 seed)
{
	g_RandomSeed16_1 = seed;
	g_RandomSeed16_2 = seed | 0x0001;
}

//-----------------------------------------------------------------------------
// Generates 16-bit pseudorandom numbers with a period of 65535
// Combined LFSR/LCG (16-bit seeds) (https://wikiti.brandonw.net/index.php?title=Z80_Routines:Math:Random)
// Inputs:		(seed1) contains a 16-bit seed value
//				(seed2) contains a NON-ZERO 16-bit seed value
// Outputs:		HL is the result
//				BC is the result of the LCG, so not that great of quality
//				DE is preserved
// cycle: 4,294,901,760 (almost 4.3 billion)
// 26 bytes, 160 cycles
__NAKED u16 Math_GetRandom16()
{
	__asm
		ld hl,(g_RandomSeed16_1)
		ld b,h
		ld c,l
		add hl,hl
		add hl,hl
		inc l
		add hl,bc
		ld (g_RandomSeed16_1),hl
		ld hl,(g_RandomSeed16_2)
		add hl,hl
		sbc a,a
		and 0x2D	// 0b00101101
		xor l
		ld l,a
		ld (g_RandomSeed16_2),hl
		add hl,bc
		ret
	__endasm;
}

#endif
