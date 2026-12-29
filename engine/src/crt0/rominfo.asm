;------------------------------------------------------------------------------
; Save the Main-ROM information before the BIOS leaves page 0, then call
; the event before the BIOS is released (BIOS_RELEASE)
;------------------------------------------------------------------------------
	ld		a,(ROMVER)
	ld		(g_VersionROM),a
	ld		a,(MSXVER)
	ld		(g_VersionMSX),a
#if BIOS_RELEASE
	.globl	BIOS_OnRelease
crt0_bios_release:
	call	BIOS_OnRelease
#endif
