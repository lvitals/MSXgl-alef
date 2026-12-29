;------------------------------------------------------------------------------
; Check for skip key press
;------------------------------------------------------------------------------
#if ROM_SKIP == SKIP_ALL
crt0_check_rom_skip:
	in		a,(PPI_C)
	and		0xF0					; only change bits 0-3
	or		7						; check row number 7
	out		(PPI_C),a
	in		a,(PPI_B)				; read row into A
	and		ROM_SKIP_KEY
	ret		z
#endif
