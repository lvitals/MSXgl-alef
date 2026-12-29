;------------------------------------------------------------------------------
; Banked call trampoline (ROM_BCALL): set_bank selects the segment in A in
; the bank of the banked calls, get_bank returns it in A
;------------------------------------------------------------------------------
#if ROM_BCALL
	.globl	set_bank
set_bank:
	ld		(BANKED_ADDR),a			; Address used to switch default bank for banked call
	ld		(g_CurrentSegment),a
	ret

	.globl	get_bank
get_bank:
	ld		a,(g_CurrentSegment)
	ret
#endif
