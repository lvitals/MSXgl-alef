;------------------------------------------------------------------------------
; BASIC binary header (BLOAD): ID byte, start, end and execution addresses;
; the file is loaded from the byte after the header. The end is the first
; byte past .data and .bss, which the image holds.
;------------------------------------------------------------------------------
crt0_basic_header:
	.db		0xFE					; ID byte
	.dw		crt0_basic_start		; Start address
#if (ADDR_RAM + 0)
	.dw		__load_end				; End address (the variables are elsewhere)
#else
	.dw		__end					; End address
#endif
	.dw		crt0_basic_exec			; Execution address

crt0_basic_start:
#include "app_sign.asm"
crt0_basic_exec:
