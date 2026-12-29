;------------------------------------------------------------------------------
; Start of the ROM initialization, common to every ROM crt0: slot ID (the
; BIOS calls the ROM with it in C), MSX version check, boot skip, delayed
; boot, stack at the top of free memory and heap address
;------------------------------------------------------------------------------
crt0_init:
	; Backup ROM slot ID
	ld		a,c
	ld		(g_ROMSlotID),a

#include "check_msx.asm"
#include "skip_boot.asm"
#include "delay_boot.asm"

	di
	; Set stack address at the top of free memory
	ld		sp,(HIMEM)

	; Initialize heap address: the first byte past .data and .bss
	ld		hl,__end
	ld		(g_HeapStartAddress),hl
