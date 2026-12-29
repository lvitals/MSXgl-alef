;------------------------------------------------------------------------------
; Banked call trampoline (ROM_BCALL): set_bank selects the segment in A in
; the bank of the banked calls (0 to 255, for every mapper), get_bank returns it in A
;------------------------------------------------------------------------------
#if ROM_BCALL
	.globl	set_bank
set_bank:
#if ROM_MAPPER == ROM_YAMANOOTO
	push	af
	xor		a
	ld		(YAMA_OFFR),a			; High bits of the segment = 0
	pop		af
#endif
	ld		(BANKED_ADDR),a			; Address used to switch default bank for banked call
	ld		(g_CurrentSegment),a
#if ROM_MAPPER == ROM_NEO8 || ROM_MAPPER == ROM_NEO16 || ROM_MAPPER == ROM_YAMANOOTO || ROM_MAPPER == ROM_ASCII16X || ROM_MAPPER == ROM_POPOLON
	xor		a						; 16-bit segments: high part = 0
#if ROM_MAPPER == ROM_NEO8 || ROM_MAPPER == ROM_NEO16 || ROM_MAPPER == ROM_POPOLON
	ld		(BANKED_ADDR+1),a
#endif
	ld		(g_CurrentSegment+1),a
	ld		a,(g_CurrentSegment)	; A is kept
#endif
	ret

	.globl	get_bank
get_bank:
	ld		a,(g_CurrentSegment)
	ret
#endif
