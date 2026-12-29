; ____________________________
; ██▀███▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄       ▄▄   ▄▄
; ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██ ▀ ██▄▀ ██▀ █ ██
; █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▀█▄▀ ██   ▀█▄ ▀▄█▀
; ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
;  by Guillaume 'Aoineko' Blanchard under CC-BY-AS license
;──────────────────────────────────────────────────────────────────────────────
; crt0 header for Basic's binary program
;──────────────────────────────────────────────────────────────────────────────
; Code address: 0x8000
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
	; Binary program header
#include "basic_header.asm"

;------------------------------------------------------------------------------
; Initialization code (.data and .bss are loaded with the program)
crt0_init:
	di
#include "check_msx.asm"
#include "init_ram.asm"

crt0_start:
	; start main() function
	ei
	jp		main

;------------------------------------------------------------------------------
	.data

	.globl	g_HeapStartAddress
g_HeapStartAddress:
	.dw		__end
