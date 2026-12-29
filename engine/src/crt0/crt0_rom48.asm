; ____________________________
; ██▀███▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄       ▄▄   ▄▄
; ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██ ▀ ██▄▀ ██▀ █ ██
; █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▀█▄▀ ██   ▀█▄ ▀▄█▀
; ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
;  by Guillaume 'Aoineko' Blanchard under CC-BY-AS license
;──────────────────────────────────────────────────────────────────────────────
; crt0 header for 48/64KB ROM program
;──────────────────────────────────────────────────────────────────────────────
; ROM address: 0x0000 (page 0, free for the _p0 code, to 2 or 3); the
; program lies at offset 0x4000 of the image (LOAD ROM AT), and
; g_FirstAddr (0x0000) comes from the link (--defsym)
; Code address: 0x4000
; Data address: 0xC000
;──────────────────────────────────────────────────────────────────────────────
#include "defines.asm"

#define CRT0_ROMINFO		(ROM_RAMISR != RAMISR_NONE)
#define ROM_HEADER_INIT		crt0_init

;==============================================================================
; ROM
;==============================================================================
	.text

;------------------------------------------------------------------------------
; Header
	.globl	g_HeaderAddr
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
