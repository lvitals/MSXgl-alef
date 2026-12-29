; ____________________________
; ██▀███▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄       ▄▄   ▄▄
; ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██ ▀ ██▄▀ ██▀ █ ██
; █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▀█▄▀ ██   ▀█▄ ▀▄█▀
; ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
;  by Guillaume 'Aoineko' Blanchard under CC-BY-AS license
;──────────────────────────────────────────────────────────────────────────────
; crt0 header for 48/64KB ROM program with its own ISR
;──────────────────────────────────────────────────────────────────────────────
; ROM address: 0x0000 (page 0, with the ISR at 0x0038 from crt0_isr_p0.asm,
; to 2 or 3); the program lies at offset 0x4000 of the image (LOAD ROM
; AT), and g_FirstAddr (0x0000) comes from the link (--defsym)
; Code address: 0x4000
; Data address: 0xC000 (0xC1C4 with RAMISR_PAGE3)
;──────────────────────────────────────────────────────────────────────────────
#include "defines.asm"

#define CRT0_ROMINFO		1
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

	; Set Page 0 & 2 at the same slot than the Page 1 one
#include "p1_to_p02.asm"

	; Install ISR in RAM in page 3
#if ROM_RAMISR == RAMISR_PAGE3
#include "ram_isr.asm"
#endif

	; Initialize globals
#include "init_globals.asm"

#include "rom_start.asm"

;==============================================================================
; RAM
;==============================================================================
#include "ram_vars.asm"
