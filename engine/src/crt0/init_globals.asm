;------------------------------------------------------------------------------
; Initialize globals: .data from its image in the ROM, .bss cleared (the
; LOAD ROM symbols of the linker), except the variables of the crt0
; (crt0_ram_start..crt0_ram_end), which it may have set already
;------------------------------------------------------------------------------
crt0_init_globals:
	ld		hl,__data_end
	ld		de,__data_start
	or		a
	sbc		hl,de
	ld		b,h
	ld		c,l						; BC=size of .data
	ld		a,b
	or		c
	jr		z,crt0_init_bss
	ld		hl,__data_load_start
	ldir
crt0_init_bss:
	ld		hl,__bss_start
	ld		de,crt0_ram_start
	call	crt0_clear
	ld		hl,crt0_ram_end
	ld		de,__bss_end
	call	crt0_clear
	jr		crt0_init_end

	; Clear HL..DE-1
crt0_clear:
	ex		de,hl
	or		a
	sbc		hl,de
	ret		z
	ret		c
	ld		b,h
	ld		c,l						; BC=size
	ld		h,d
	ld		l,e
	ld		(hl),0
	dec		bc
	ld		a,b
	or		c
	ret		z
	inc		de
	ldir							; each byte copies the zero before it
	ret
crt0_init_end:
