;------------------------------------------------------------------------------
; Variables of the crt0 in RAM (.bss). They sit between crt0_ram_start and
; crt0_ram_end, which the clearing of .bss leaves untouched: the crt0 sets
; some of them before the globals are initialized.
;------------------------------------------------------------------------------
	.bss
crt0_ram_start:

	.globl	g_HeapStartAddress
g_HeapStartAddress:
	.ds		2

	.globl	g_ROMSlotID
g_ROMSlotID:
	.ds		1

#if CRT0_ROMINFO
	; Main-ROM information, saved before the BIOS leaves page 0
	.globl	g_VersionROM
g_VersionROM:
	.ds		1
	.globl	g_VersionMSX
g_VersionMSX:
	.ds		1
#endif

	; Segment selected in each bank; g_CurrentSegment is the bank of
	; the banked calls
#if ROM_MAPPER == ROM_ASCII8 || ROM_MAPPER == ROM_KONAMI || ROM_MAPPER == ROM_KONAMI_SCC
	.globl	g_Bank0Segment
	.globl	g_Bank1Segment
	.globl	g_Bank2Segment
	.globl	g_Bank3Segment
	.globl	g_CurrentSegment
g_Bank0Segment:		.ds 1
g_Bank1Segment:		.ds 1
g_CurrentSegment:
g_Bank2Segment:		.ds 1
g_Bank3Segment:		.ds 1
#elif ROM_MAPPER == ROM_ASCII16
	.globl	g_Bank0Segment
	.globl	g_Bank1Segment
	.globl	g_CurrentSegment
g_Bank0Segment:		.ds 1
g_CurrentSegment:
g_Bank1Segment:		.ds 1
#elif ROM_MAPPER == ROM_NEO8
	.globl	g_Bank0Segment
	.globl	g_Bank1Segment
	.globl	g_Bank2Segment
	.globl	g_Bank3Segment
	.globl	g_Bank4Segment
	.globl	g_Bank5Segment
	.globl	g_CurrentSegment
g_Bank0Segment:		.ds 2
g_Bank1Segment:		.ds 2
g_Bank2Segment:		.ds 2
g_Bank3Segment:		.ds 2
g_CurrentSegment:
g_Bank4Segment:		.ds 2
g_Bank5Segment:		.ds 2
#elif ROM_MAPPER == ROM_NEO16
	.globl	g_Bank0Segment
	.globl	g_Bank1Segment
	.globl	g_Bank2Segment
	.globl	g_CurrentSegment
g_Bank0Segment:		.ds 2
g_Bank1Segment:		.ds 2
g_CurrentSegment:
g_Bank2Segment:		.ds 2
#elif ROM_MAPPER == ROM_YAMANOOTO || ROM_MAPPER == ROM_POPOLON
	.globl	g_Bank0Segment
	.globl	g_Bank1Segment
	.globl	g_Bank2Segment
	.globl	g_Bank3Segment
	.globl	g_CurrentSegment
g_Bank0Segment:		.ds 2
g_Bank1Segment:		.ds 2
g_CurrentSegment:
g_Bank2Segment:		.ds 2
g_Bank3Segment:		.ds 2
#elif ROM_MAPPER == ROM_ASCII16X
	.globl	g_Bank0Segment
	.globl	g_Bank1Segment
	.globl	g_CurrentSegment
g_Bank0Segment:		.ds 2
g_CurrentSegment:
g_Bank1Segment:		.ds 2
#endif

crt0_ram_end:
	.text
