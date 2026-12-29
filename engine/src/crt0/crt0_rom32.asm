; ____________________________
; ██▀███▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄       ▄▄   ▄▄
; ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██ ▀ ██▄▀ ██▀ █ ██
; █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▀█▄▀ ██   ▀█▄ ▀▄█▀
; ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
;  by Guillaume 'Aoineko' Blanchard under CC-BY-AS license
;──────────────────────────────────────────────────────────────────────────────
; crt0 header for 32KB ROM program
;──────────────────────────────────────────────────────────────────────────────
; Code address: 0x4000 (pages 1 and 2)
; Data address: 0xC000 (page 3)
;──────────────────────────────────────────────────────────────────────────────
#include "defines.asm"

#define CRT0_ROMINFO		(ROM_RAMISR != RAMISR_NONE)
#define ROM_HEADER_INIT		crt0_init

;==============================================================================
; ROM
;==============================================================================
	.text

	.globl	g_FirstAddr
	.globl	g_HeaderAddr
g_FirstAddr:
g_HeaderAddr:
#include "rom_header.asm"

;------------------------------------------------------------------------------
; Initialization code
#include "rom_init.asm"

	; Set Page 2 slot equal to Page 1 slot
#include "p1_to_p2.asm"

	; Initialize globals
#include "init_globals.asm"

	; Install ISR in RAM (if ROM_RAMISR is set)
#include "ram_isr.asm"

#include "rom_start.asm"

;==============================================================================
; RAM
;==============================================================================
#include "ram_vars.asm"
