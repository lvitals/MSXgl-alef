;------------------------------------------------------------------------------
; Set page #2 at the same slot than the page #1 (32K ROM)
;------------------------------------------------------------------------------
crt0_p1_to_p2:
	in		a,(PPI_A)				; A=[P3|P2|P1|P0] Get primary slots info
	rrca
	rrca							; A=[P0|P3|P2|P1]
	and		a,0b00000011			; A=[00|00|00|P1] Save Page 1 primary slot
	ld		c,a						; C=[00|00|00|P1]
	ld		hl,EXPTBL				; HL=&EXPTBL
	add		a,l
	ld		l,a
	ld		a,(hl)					; A=EXPTBL[P1]    See if the slot is expanded or not
	and		a,0x80					; A=[X|000|00|00] Keep only expansion flag
	or		a,c						; A=[X|000|00|P1] Set MSB if so
	ld		c,a						; C=[X|000|00|P1] Save it to [C]
	inc		l						;                 Point to the SLTTBL entry of the primary slot
	inc		l
	inc		l
	inc		l
	ld		a,(hl)					; A=SLTTBL[P1]    Get what is currently output to expansion slot register
	and		a,0b00001100			; A=[00|00|S1|00]
	or		c						; A=[X|000|S1|P1] Finally form slot address
	ld		h,0x80					; H=Page 2
	call	ENASLT					;                 Enable the slot of page 1 in page 2
