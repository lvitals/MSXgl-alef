; ____________________________
; ██▀███▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄       ▄▄   ▄▄
; ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██ ▀ ██▄▀ ██▀ █ ██
; █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▀█▄▀ ██   ▀█▄ ▀▄█▀
; ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
;  by Guillaume 'Aoineko' Blanchard under CC-BY-AS license
;──────────────────────────────────────────────────────────────────────────────
; crt0 header for MSX-DOS program
;──────────────────────────────────────────────────────────────────────────────
; Code address: 0x0100
; Data address: right after the code
;──────────────────────────────────────────────────────────────────────────────
#include "defines.asm"

;==============================================================================
; RAM
;==============================================================================
	.text

	.globl	g_FirstAddr
	.globl	g_HeaderAddr
g_FirstAddr:
g_HeaderAddr:
#if APP_SIGN
	jr		crt0_init
#include "app_sign.asm"
#endif

;------------------------------------------------------------------------------
; Initialization code (.data and .bss are loaded with the program)
crt0_init:
	call	SETRAM
	di
#include "init_ram.asm"

#if DOS_ISR
	; ISR at 0x0038: a jump to the one of the program
	ld		a,0xC3					; JP
	ld		(0x0038),a
	ld		hl,crt0_interrupt_start
	ld		(0x0039),hl
	jp		crt0_install_isr
#include "isr.asm"
crt0_install_isr:
#endif

#if DOS_PARSEARG
	;--- Build the parameter pointers table on 0x100, and terminate each
	;    parameter with 0. MSX-DOS places the command line length at 0x80
	;    (one byte), and the command line itself at 0x81 (up to 127
	;    characters).
	;* Check if there are any parameters at all
	ld		a,(0x0080)				; Get parameters line length
	or		a
	ld		c,0						; Initialize parameters counter
	jr		z,crt0_start			; Skip parameters parsing
	;* Terminate command line with 0 (DOS 2 does this automatically but
	;  DOS 1 does not)
	ld		hl,0x0081
	ld		bc,(0x0080)
	ld		b,0
	add		hl,bc
	ld		(hl),0
	;* Copy the command line processing code to 0xC000 and execute it
	;  from there, this way the memory of the original code can be
	;  recycled for the parameter pointers table. (The space from 0x100
	;  up to the copied code can be used, this is room for about 40
	;  parameters.)
	ld		hl,crt0_param_end
	ld		de,crt0_param_start
	or		a
	sbc		hl,de
	ld		b,h
	ld		c,l
	ex		de,hl
	ld		de,0xC000
	ldir
	;* Initialize registers and jump to the loop routine
	ld		hl,0x0081				; Command line pointer
	ld		c,0						; Number of params found
	ld		ix,0x100				; Params table pointer
	ld		de,crt0_start			; To continue execution at crt0_start
	push	de						; when the routine RETs
	jp		0xC000

	;>>> Command line processing routine begin (relative jumps only)
crt0_param_start:
	;* Loop over the command line: skip spaces
crt0_param_loop:
	ld		a,(hl)
	or		a						; Command line end found?
	ret		z
	cp		32
	jr		nz,crt0_param_found
	inc		hl
	jr		crt0_param_loop
	;* Parameter found: add its address to params table...
crt0_param_found:
	ld		(ix+0),l
	ld		(ix+1),h
	inc		ix
	inc		ix
	inc		c
	ld		a,c						; protection against too many parameters
	cp		40
	ret		nc
	;* ...and skip chars until finding a space or command line end
crt0_param_loop2:
	ld		a,(hl)
	or		a						; Command line end found?
	ret		z
	cp		32
	jr		nz,crt0_param_nospc		; If space found, set it to 0 (string terminator)...
	ld		(hl),0
	inc		hl
	jr		crt0_param_loop			;...and return to space skipping loop
crt0_param_nospc:
	inc		hl
	jr		crt0_param_loop2
crt0_param_end:
	;>>> Command line processing routine end

crt0_start:
	; Start main(argc, argv) function
	ei
	ld		de,0x100				; Parameters
	push	de
	ld		b,0						; Parameters number
	push	bc
	call	main
	pop		de
	pop		de
#else
crt0_start:
	; Start main() function
	ei
	call	main
#endif
	; Exit program and return value of main
	ld		b,l
	ld		c,DOS_TERM
	call	BDOS					; Try the DOS-2 termination function (_TERM)
	ld		c,DOS_TERM0
	jp		BDOS					; Otherwise, try the DOS-1 termination function (0)

;------------------------------------------------------------------------------
	.data

	.globl	g_HeapStartAddress
g_HeapStartAddress:
	.dw		__end
