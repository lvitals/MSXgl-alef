;------------------------------------------------------------------------------
; Delay boot using STKE hook
;------------------------------------------------------------------------------
#if ROM_DELAY
#if ROM_SKIP == SKIP_DELAY
crt0_bdos_skip:
	in		a,(PPI_C)
	and		0xF0					; only change bits 0-3
	or		7						; check row number 7
	out		(PPI_C),a
	in		a,(PPI_B)				; read row into A
	and		ROM_SKIP_KEY
	jp		z,crt0_bdos_end
#endif

	; Setup the hook H.STKE to run the ROM with disk support
crt0_bdos_install:
	ld		a,c						; Get the ROM slot number
	ld		hl,crt0_bdos_hook
	ld		de,H_STKE
	ld		bc,4
	ldir							; Copy the routine to execute the ROM to the hook
	ld		(H_STKE+1),a			; Put the ROM slot number to the hook
	ret								; Back to slots scanning

	; Routine to execute the ROM
crt0_bdos_hook:
	rst		0x30					; Inter-slot call
	.db		1						; This byte will be replaced by the slot number of ROM
	.dw		crt0_bdos_resume		; Address to execute the ROM

	; Remove the hook and resume the ROM boot sequence
crt0_bdos_resume:
	ld		a,0xC9					; 'ret' instruction
	ld		(H_STKE),a

crt0_bdos_end:
#endif
