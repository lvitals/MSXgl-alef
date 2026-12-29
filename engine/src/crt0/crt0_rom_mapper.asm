; ____________________________
; ██▀███▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄       ▄▄   ▄▄
; ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██ ▀ ██▄▀ ██▀ █ ██
; █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▀█▄▀ ██   ▀█▄ ▀▄█▀
; ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
;  by Guillaume 'Aoineko' Blanchard under CC-BY-AS license
;──────────────────────────────────────────────────────────────────────────────
; crt0 header for mapped ROM program
;──────────────────────────────────────────────────────────────────────────────
; Code address: 0x4000 (the first segments, in pages 1 and 2)
; Data address: 0xC000
;──────────────────────────────────────────────────────────────────────────────
#include "defines.asm"

#define CRT0_ROMINFO		(ROM_RAMISR != RAMISR_NONE)
#define ROM_HEADER_INIT		crt0_init

#if ROM_MAPPER == ROM_PLAIN
	#error "crt0_rom_mapper: ROM_MAPPER is not set"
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

	; Set Page 2 slot equal to Page 1 slot
#include "p1_to_p2.asm"

	; Install ISR in RAM (if ROM_RAMISR is set)
#include "ram_isr.asm"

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
