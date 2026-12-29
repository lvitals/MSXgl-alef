;------------------------------------------------------------------------------
; Interrupt Service Routine (ROM_ISR), from crt0_interrupt_start to
; crt0_interrupt_end; it calls the handlers of the engine
;------------------------------------------------------------------------------
#if ROM_ISR == ISR_ALL
;..............................................................................
; All interruption ISR
crt0_interrupt_start:
	; Backup registers
	push	af
	push	hl
	push	de
	push	bc
	exx
	ex		af,af'
	push	af
	push	hl
	push	de
	push	bc
	push	iy
	push	ix
	; Call interruption handler
	call	VDP_InterruptHandler
	; Restore registers
	pop		ix
	pop		iy
	pop		bc
	pop		de
	pop		hl
	pop		af
	ex		af,af'
	exx
	pop		bc
	pop		de
	pop		hl
	pop		af
	ei
	reti
crt0_interrupt_end:

#elif ROM_ISR == ISR_VBLANK
;..............................................................................
; V-Blank ISR
crt0_interrupt_start:
	; Skip interruptions that do not come from the VDP.
	push	af
#if ISR_SET_S0
	; Reset R#15 to S#0
	xor		a
	out		(VDP_A),a
	ld		a,0x80+15
	out		(VDP_A),a
#endif
	in		a,(VDP_S)
	rlca
	jr		nc,crt0_interrupt_skip
	; Backup registers
	push	hl
	push	de
	push	bc
	exx
	ex		af,af'
	push	af
	push	hl
	push	de
	push	bc
	push	iy
	push	ix
	; Call VDP interruption handler
	call	VDP_InterruptHandler
	; Restore registers
	pop		ix
	pop		iy
	pop		bc
	pop		de
	pop		hl
	pop		af
	ex		af,af'
	exx
	pop		bc
	pop		de
	pop		hl
crt0_interrupt_skip:
	pop		af
	ei
	reti
crt0_interrupt_end:

#elif ROM_ISR == ISR_VHBLANK
;..............................................................................
; V-Blank & H-Blank ISR
crt0_interrupt_start:
	; Backup registers
	push	af
	push	hl
	push	de
	push	bc
	exx
	ex		af,af'
	push	af
	push	hl
	push	de
	push	bc
	push	iy
	push	ix
#if ISR_SET_S0
	; Reset R#15 to S#0
	xor		a
	out		(VDP_A),a
	ld		a,0x80+15
	out		(VDP_A),a
#endif
	; Check V-Blank
	in		a,(VDP_S)				; Get S#0 value
	rlca
	call	c,VDP_InterruptHandler	; Call VDP interruption handler
	; Check H-Blank
	ld		a,1
	out		(VDP_A),a
	ld		a,0x80+15
	out		(VDP_A),a
	in		a,(VDP_S)
	rrca							; Call H-Blank if bit #0 of S#1 is set
	call	c,VDP_HBlankHandler
	; Reset R#15 to S#0
	xor		a
	out		(VDP_A),a
	ld		a,0x80+15
	out		(VDP_A),a
	; Restore registers
	pop		ix
	pop		iy
	pop		bc
	pop		de
	pop		hl
	pop		af
	ex		af,af'
	exx
	pop		bc
	pop		de
	pop		hl
	pop		af
	ei
	reti
crt0_interrupt_end:

#elif ROM_ISR == ISR_V9990
;..............................................................................
; V9990 ISR
crt0_interrupt_start:
	; Skip interruptions that do not come from the VDP.
	push	af
	in		a,(V9_P06)
	or		a
	jr		z,crt0_interrupt_skip	; Quick skip (before full register backup)
	; Backup registers
	push	hl
	push	de
	push	bc
	exx
	ex		af,af'
	push	af
	push	hl
	push	de
	push	bc
	push	iy
	push	ix
	; Call VDP interruption handler
	in		a,(V9_P06)				; Get P#6 again (quicker than push/pop the value)
	out		(V9_P06),a				; Reset interrupt bits
	; V-Blank interruption
	rra
	call	c,V9_InterruptVBlank
	; H-Blank interruption
	rra
	call	c,V9_InterruptHBlank
	; Command end interruption
	rra
	call	c,V9_InterruptCommand
	; Restore registers
	pop		ix
	pop		iy
	pop		bc
	pop		de
	pop		hl
	pop		af
	ex		af,af'
	exx
	pop		bc
	pop		de
	pop		hl
crt0_interrupt_skip:
	pop		af
	ei
	reti
crt0_interrupt_end:

#else
	#error "isr.asm: ROM_ISR has no interrupt routine"
#endif
