; ____________________________
; ██▀███▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄       ▄▄   ▄▄
; ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██ ▀ ██▄▀ ██▀ █ ██
; █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▀█▄▀ ██   ▀█▄ ▀▄█▀
; ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
;  by Guillaume 'Aoineko' Blanchard under CC-BY-AS license
;──────────────────────────────────────────────────────────────────────────────
; crt0 header for Basic's USR driver
;──────────────────────────────────────────────────────────────────────────────
; Code address: ADDR_BOOT (0xC000 by default)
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
#define INIT_RAM_ONCE
#include "init_ram.asm"
crt0_start:
	jp		main
#if (ADDR_RAM + 0)
crt0_ram_once:
	.db		0
#endif

;------------------------------------------------------------------------------
	.data

	.globl	g_HeapStartAddress
g_HeapStartAddress:
	.dw		__end
