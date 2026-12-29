;------------------------------------------------------------------------------
; Initialize the ROM mapper: the first segments in the banks, and their
; numbers in g_Bank<N>Segment
;------------------------------------------------------------------------------
crt0_init_mapper:
#if ROM_MAPPER == ROM_ASCII8 || ROM_MAPPER == ROM_KONAMI_SCC
	xor		a
	ld		(BANK0_ADDR),a			; Segment 0 in Bank 0
	ld		(g_Bank0Segment),a
	inc		a
	ld		(BANK1_ADDR),a			; Segment 1 in Bank 1
	ld		(g_Bank1Segment),a
	inc		a
	ld		(BANK2_ADDR),a			; Segment 2 in Bank 2
	ld		(g_Bank2Segment),a
	inc		a
	ld		(BANK3_ADDR),a			; Segment 3 in Bank 3
	ld		(g_Bank3Segment),a

#elif ROM_MAPPER == ROM_ASCII16 || ROM_MAPPER == ROM_ASCII16X
	xor		a
	ld		(BANK0_ADDR),a			; Segment 0 in Bank 0
	ld		(g_Bank0Segment),a
	inc		a
	ld		(BANK1_ADDR),a			; Segment 1 in Bank 1
	ld		(g_Bank1Segment),a
#if ROM_MAPPER == ROM_ASCII16X
	xor		a
	ld		(g_Bank0Segment+1),a	; 16-bit segment numbers
	ld		(g_Bank1Segment+1),a
#endif

#elif ROM_MAPPER == ROM_KONAMI
	xor		a
	ld		(g_Bank0Segment),a		; Bank 0 is fixed on segment 0
	inc		a
	ld		(BANK1_ADDR),a			; Segment 1 in Bank 1
	ld		(g_Bank1Segment),a
	inc		a
	ld		(BANK2_ADDR),a			; Segment 2 in Bank 2
	ld		(g_Bank2Segment),a
	inc		a
	ld		(BANK3_ADDR),a			; Segment 3 in Bank 3
	ld		(g_Bank3Segment),a

#elif ROM_MAPPER == ROM_NEO8
	ld		hl,0x0000
	ld		(BANK2_ADDR),hl			; Segment 0 in Bank 2
	ld		(g_Bank2Segment),hl
	inc		hl
	ld		(BANK3_ADDR),hl			; Segment 1 in Bank 3
	ld		(g_Bank3Segment),hl
	inc		hl
	ld		(BANK4_ADDR),hl			; Segment 2 in Bank 4
	ld		(g_Bank4Segment),hl
	inc		hl
	ld		(BANK5_ADDR),hl			; Segment 3 in Bank 5
	ld		(g_Bank5Segment),hl
	inc		hl
	ld		(BANK0_ADDR),hl			; Segment 4 in Bank 0
	ld		(g_Bank0Segment),hl
	inc		hl
	ld		(BANK1_ADDR),hl			; Segment 5 in Bank 1
	ld		(g_Bank1Segment),hl

#elif ROM_MAPPER == ROM_NEO16
	ld		hl,0x0000
	ld		(BANK1_ADDR),hl			; Segment 0 in Bank 1
	ld		(g_Bank1Segment),hl
	inc		hl
	ld		(BANK2_ADDR),hl			; Segment 1 in Bank 2
	ld		(g_Bank2Segment),hl
	inc		hl
	ld		(BANK0_ADDR),hl			; Segment 2 in Bank 0
	ld		(g_Bank0Segment),hl

#elif ROM_MAPPER == ROM_YAMANOOTO
	ld		a,YAMA_ENAR_REGEN
	ld		(YAMA_ENAR),a			; Enable mapper
	xor		a
	ld		(YAMA_OFFR),a			; Set mapper offset to 0
	ld		(YAMA_CFGR),a			; Clear configuration
	ld		(BANK0_ADDR),a			; Segment 0 in Bank 0
	inc		a
	ld		(BANK1_ADDR),a			; Segment 1 in Bank 1
	inc		a
	ld		(BANK2_ADDR),a			; Segment 2 in Bank 2
	inc		a
	ld		(BANK3_ADDR),a			; Segment 3 in Bank 3
	ld		hl,0x0000
	ld		(g_Bank0Segment),hl
	inc		hl
	ld		(g_Bank1Segment),hl
	inc		hl
	ld		(g_Bank2Segment),hl
	inc		hl
	ld		(g_Bank3Segment),hl

#elif ROM_MAPPER == ROM_POPOLON
	; 16-bit mapper mode
	ld		a,(g_ROMSlotID)
	ld		hl,POPOLON_CFGR
	ld		e,POPOLON_CFGR_M16
	call	WRSLT
	; Initialize banks register
	ld		hl,0x0000
	ld		(BANK0_ADDR),hl			; Segment 0 in Bank 0
	ld		(g_Bank0Segment),hl
	inc		l
	ld		(BANK1_ADDR),hl			; Segment 1 in Bank 1
	ld		(g_Bank1Segment),hl
	inc		l
	ld		(BANK2_ADDR),hl			; Segment 2 in Bank 2
	ld		(g_Bank2Segment),hl
	inc		l
	ld		(BANK3_ADDR),hl			; Segment 3 in Bank 3
	ld		(g_Bank3Segment),hl

#else
	#error "init_mapper.asm: ROM_MAPPER is not a ROM mapper"
#endif
