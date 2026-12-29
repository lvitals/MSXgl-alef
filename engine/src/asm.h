// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// Assembler fragments for __asm__ templates: each macro is a string of
// instructions, one per line, to be concatenated with the others.
//─────────────────────────────────────────────────────────────────────────────
#pragma once

//-----------------------------------------------------------------------------
// Text of a constant expression, for a template (`"ld a," ASM_STR(VALUE)`)
//-----------------------------------------------------------------------------
#define ASM_STR2(a)			#a
#define ASM_STR(a)			ASM_STR2(a)

// An immediate value, for a template (`"ld a," ASM_IMM(VDP_REG(14))`): a
// unary plus in front, so a parenthesized expression is not read as memory
#define ASM_IMM(a)			"+" ASM_STR(a)

//-----------------------------------------------------------------------------
// Optimized assembler bits shift
//-----------------------------------------------------------------------------

#define RShift(a)			RShift_##a
#define RShift_1			srl a
#if !defined(__ASSEMBLER__)
__asm
	.macro	RShift_2
	rrca
	rrca
	and a,0x3F
	.endm
	.macro	RShift_3
	rrca
	rrca
	rrca
	and a,0x1F
	.endm
	.macro	RShift_4
	rlca
	rlca
	rlca
	rlca
	and a,0x0F
	.endm
	.macro	RShift_5
	rlca
	rlca
	rlca
	and a,0x07
	.endm
	.macro	RShift_6
	rlca
	rlca
	and a,0x03
	.endm
	.macro	RShift_7
	rlca
	and a,0x01
	.endm
	.macro	LShift_2
	add a,a
	add a,a
	.endm
	.macro	LShift_3
	add a,a
	add a,a
	add a,a
	.endm
	.macro	LShift_4
	add a,a
	add a,a
	add a,a
	add a,a
	.endm
	.macro	LShift_5
	rrca
	rrca
	rrca
	and a,0xE0
	.endm
	.macro	LShift_6
	rrca
	rrca
	and a,0xC0
	.endm
	.macro	LShift_7
	rrca
	and a,0x80
	.endm
	.macro	Wait10
	nop
	nop
	.endm
	.macro	Wait11
	scf
	ret nc
	.endm
	.macro	Wait13
	jr 1f
1:
	.endm
	.macro	Wait15
	nop
	nop
	nop
	.endm
	.macro	Wait16
	cp (hl)
	cp (hl)
	.endm
	.macro	Wait17
	scf
	ret nc
	ret nc
	.endm
	.macro	Wait18
	nop
	nop
	cp (hl)
	.endm
	.macro	Wait19
	nop
	bit 0,(hl)
	.endm
	.macro	Wait20
	nop
	nop
	nop
	nop
	.endm
	.macro	Wait22
	cp (hl)
	bit 0,(hl)
	.endm
	.macro	Wait23
	push af
	pop af
	.endm
	.macro	Wait24
	cp (hl)
	cp (hl)
	cp (hl)
	.endm
	.macro	Wait25
	nop
	nop
	nop
	nop
	nop
	.endm
	.macro	Wait26
	nop
	cp (iy+0)
	.endm
	.macro	Wait27
	nop
	cp (hl)
	bit 0,(hl)
	.endm
	.macro	Wait28
	nop
	push af
	pop af
	.endm
	.macro	Wait29
	cp (iy+0)
	cp (hl)
	.endm
	.macro	Wait30
	bit 0,(hl)
	cp (hl)
	cp (hl)
	.endm
	.macro	NCtoBool
	ld a,0
	adc a,0xFF
	.endm
__endasm;
#endif

#define LShift(a)			LShift_##a
#define LShift_1			add a,a

//-----------------------------------------------------------------------------
// Waits of a given number of Z80 cycles
//-----------------------------------------------------------------------------

#define Wait5				nop
#define Wait8				cp (hl)
#define Wait14				bit 0,(hl)
#define Wait21				cp (iy+0)

//-----------------------------------------------------------------------------
// Carry flag to boolean in A
//-----------------------------------------------------------------------------

#define CtoBool				sbc a,a

//-----------------------------------------------------------------------------
// R800 instructions, as bytes: the code runs on a Z80 too, and takes the
// R800 path only once it knows the processor
//-----------------------------------------------------------------------------

#define mulub___a_a			.db 0xED,0xF9		// mulub a,a	/!\ Not guaranteed to work properly
#define mulub___a_b			.db 0xED,0xC1		// mulub a,b
#define mulub___a_c			.db 0xED,0xC9		// mulub a,c
#define mulub___a_d			.db 0xED,0xD1		// mulub a,d
#define mulub___a_e			.db 0xED,0xD9		// mulub a,e
#define mulub___a_h			.db 0xED,0xE1		// mulub a,h	/!\ Not guaranteed to work properly
#define mulub___a_L			.db 0xED,0xE9		// mulub a,L	/!\ Not guaranteed to work properly

#define muluw___hl_bc		.db 0xED,0xC3		// muluw hl,bc
#define muluw___hl_de		.db 0xED,0xD3		// muluw hl,de	/!\ Not guaranteed to work properly
#define muluw___hl_hl		.db 0xED,0xE3		// muluw hl,hl	/!\ Not guaranteed to work properly
#define muluw___hl_sp		.db 0xED,0xF3		// muluw hl,sp
