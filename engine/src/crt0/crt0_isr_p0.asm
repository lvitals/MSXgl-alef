; ____________________________
; ██▀███▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄       ▄▄   ▄▄
; ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██ ▀ ██▄▀ ██▀ █ ██
; █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▀█▄▀ ██   ▀█▄ ▀▄█▀
; ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
;  by Guillaume 'Aoineko' Blanchard under CC-BY-AS license
;──────────────────────────────────────────────────────────────────────────────
; ISR in page 0 of the ROM, at 0x0038
;──────────────────────────────────────────────────────────────────────────────
; A SEGMENT of the memory script, run at 0x0000: page 0 of a 48/64KB ROM
; with its own ISR (crt0_rom48_isr), or the segment that NEO-8/NEO-16 show
; in page 0 (4 or 2). Not used with RAMISR_PAGE3 (the ISR is then in RAM).
;──────────────────────────────────────────────────────────────────────────────
#include "defines.asm"

	.text
	.org	0x0038, 0xFF
#include "isr.asm"
