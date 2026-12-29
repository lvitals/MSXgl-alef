;------------------------------------------------------------------------------
; Install the ISR in RAM (ROM_RAMISR; needs 64 KB of RAM): in page 3 with
; interrupt mode 2, or in page 0 (at 0x0038) with RAM switched there. The
; RAMISR_PAGE3 tables take 0xC000..0xC1C3: the data of the program starts
; at 0xC1C4.
;------------------------------------------------------------------------------
#if ROM_RAMISR == RAMISR_PAGE3

crt0_install_ram_isr:
	jp		crt0_install_isr

	; Jump code to be installed
crt0_jump_code_start:
	jp		0xC101
crt0_jump_code_end:

	; ISR code to be installed
#include "isr.asm"

	; Copy ISR to RAM
crt0_install_isr:
	; Install vector table (257 bytes with 0xC1)
	ld		hl,0xC000
	ld		(hl),0xC1
	ld		d,h
	ld		e,l
	inc		de
	ld		bc,256
	ldir

	; Install ISR
	ld		hl,crt0_interrupt_end
	ld		de,crt0_interrupt_start
	or		a
	sbc		hl,de
	ld		b,h
	ld		c,l
	ex		de,hl
	ld		de,0xC101
	ldir

	; Install Jump
	ld		hl,crt0_jump_code_start
	ld		de,0xC1C1
	ld		bc,3
	ldir

	; Setup Interrupt mode 2
	ld		a,0xC0					; Vector table MSB
	ld		i,a
	im		2

#elif ROM_RAMISR == RAMISR_PAGE0 || ROM_RAMISR == RAMISR_SEGMENT0

crt0_install_ram_isr:
	jp		crt0_install_isr_p0

	; ISR
#include "isr.asm"

crt0_install_isr_p0:
	; Switch page 0 to RAM
#include "p3_to_p0.asm"

	; Copy ISR to RAM
crt0_install_isr:
	ld		hl,crt0_interrupt_end
	ld		de,crt0_interrupt_start
	or		a
	sbc		hl,de
	ld		b,h
	ld		c,l
	ex		de,hl
	ld		de,0x0038
	ldir

#if ROM_RAMISR == RAMISR_SEGMENT0
	; Copy a segment (the one after the main ones) to page 0, after the ISR
crt0_install_seg:
#if ROM_MAPPER == ROM_ASCII8 || ROM_MAPPER == ROM_KONAMI || ROM_MAPPER == ROM_KONAMI_SCC || ROM_MAPPER == ROM_YAMANOOTO || ROM_MAPPER == ROM_POPOLON
	ld		a,4
	ld		(BANK2_ADDR),a			; Segment 4 in Bank 2
	inc		a
	ld		(BANK3_ADDR),a			; Segment 5 in Bank 3
#elif ROM_MAPPER == ROM_ASCII16 || ROM_MAPPER == ROM_ASCII16X
	ld		a,2
	ld		(BANK1_ADDR),a			; Segment 2 in Bank 1
#elif ROM_MAPPER == ROM_NEO8
	ld		a,6
	ld		(BANK4_ADDR),a			; Segment 6 in Bank 4
	inc		a
	ld		(BANK5_ADDR),a			; Segment 7 in Bank 5
#elif ROM_MAPPER == ROM_NEO16
	ld		a,3
	ld		(BANK2_ADDR),a			; Segment 3 in Bank 2
#else
	#error "RAMISR_SEGMENT0 needs a ROM mapper"
#endif
	; Copy Segment content to RAM
	ld		hl,0x8100				; Page 2
	ld		de,0x0100				; Page 0 (after ISR)
	ld		bc,0x3F00				; 16 KB - 100h
	ldir
#endif

#elif ROM_RAMISR != RAMISR_NONE
	#error "ram_isr.asm: unknown ROM_RAMISR"
#endif
