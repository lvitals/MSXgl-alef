; ____________________________
; ██▀███▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄       ▄▄   ▄▄
; ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██ ▀ ██▄▀ ██▀ █ ██
; █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▀█▄▀ ██   ▀█▄ ▀▄█▀
; ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
;  by Guillaume 'Aoineko' Blanchard under CC-BY-AS license
;──────────────────────────────────────────────────────────────────────────────
; crt0 header for NEO-8/NEO-16 mapped ROM program
;──────────────────────────────────────────────────────────────────────────────
; Code address: 0x4000 (the first segments, in pages 1 and 2)
; Data address: 0xC000 (0xC1C4 with RAMISR_PAGE3)
; Page 0 shows the segment after the first ones (4 for NEO-8, 2 for
; NEO-16), which holds the ISR (crt0_rom_neo_isr.asm)
;──────────────────────────────────────────────────────────────────────────────
#include "defines.asm"

#define CRT0_ROMINFO		1
#define ROM_HEADER_INIT		crt0_init

#if ROM_MAPPER != ROM_NEO8 && ROM_MAPPER != ROM_NEO16
	#error "crt0_rom_neo: ROM_MAPPER must be ROM_NEO8 or ROM_NEO16"
#endif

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

	; Set Page 0 & 2 at the same slot than the Page 1 one
#include "p1_to_p02.asm"

	; Install ISR in RAM in page 3
#if ROM_RAMISR == RAMISR_PAGE3
#include "ram_isr.asm"
#endif

	; Initialize ROM mapper segment
#include "init_mapper.asm"

	; Initialize globals
#include "init_globals.asm"

#include "rom_start.asm"

	; Add banked call trampoline
#include "banked_call.asm"

;==============================================================================
; RAM
;==============================================================================
#include "ram_vars.asm"
