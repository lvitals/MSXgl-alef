;------------------------------------------------------------------------------
; Variables at a forced address (ADDR_RAM, the RAMADDR of the project): .data
; copied from its image after the code, .bss cleared (the LOAD symbols of the
; linker). Without it they are loaded with the program, right after the code.
;------------------------------------------------------------------------------
#if (ADDR_RAM + 0)
#ifdef INIT_RAM_ONCE
	; only at the first run (crt0_ram_once: a byte of the program, 0 when
	; it is loaded)
	ld		hl,crt0_ram_once
	ld		a,(hl)
	or		a
	jr		nz,crt0_ram_done
	inc		(hl)
#endif
	ld		hl,__data_end
	ld		de,__data_start
	or		a
	sbc		hl,de
	ld		b,h
	ld		c,l						; BC=size of .data
	ld		a,b
	or		c
	jr		z,crt0_ram_bss
	ld		hl,__data_load_start
	ldir
crt0_ram_bss:
	ld		hl,__bss_end
	ld		de,__bss_start
	or		a
	sbc		hl,de
	jr		z,crt0_ram_done
	ld		b,h
	ld		c,l						; BC=size of .bss
	ld		h,d
	ld		l,e
	ld		(hl),0
	dec		bc
	ld		a,b
	or		c
	jr		z,crt0_ram_done
	inc		de
	ldir							; each byte copies the zero before it
crt0_ram_done:
#endif
