;------------------------------------------------------------------------------
; ROM header: "AB", the init address, then the optional ROM and application
; signatures (ROM_SIGN, and APP_COMPANY and APP_ID of app_sign.asm)
;------------------------------------------------------------------------------
crt0_rom_header:
	.ascii	"AB"
	.dw		ROM_HEADER_INIT
	.dw		0x0000
	.dw		0x0000
	.dw		0x0000
	.dw		0x0000
	.dw		0x0000
	.dw		0x0000

#ifdef ROM_SIGN
	.ascii	ROM_SIGN
#endif

#include "app_sign.asm"
