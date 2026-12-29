;------------------------------------------------------------------------------
; Set pages #0 and #2 at the same slot than the page #1 (48K ROM)
;------------------------------------------------------------------------------
#include "rominfo.asm"

crt0_p1_to_p02:
	; Set all pages primary slot equal to page #1 one
	in		a,(PPI_A)				; A=[P3|P2|P1|P0] Get primary slots info
	ld		d,a						; D=[P3|P2|P1|P0] Backup full slots info
	and		a,0b00001100			; A=[00|00|P1|00] Mask all pages slots but P1
	ld		c,a						; C=[00|00|P1|00] Backup P1
	rrca							;                 A>>1
	rrca							; A=[00|00|00|P1] A>>1
	or		a,c						; A=[00|00|P1|P1]
	ld		c,a						; C=[00|00|P1|P1] Backup
	add		a,a						;                 A<<1
	add		a,a						; A=[00|P1|P1|00] A<<1
	add		a,a						;                 A<<1
	add		a,a						; A=[P1|P1|00|00] A<<1
	or		a,c						; A=[P1|P1|P1|P1] Merge
	out		(PPI_A),a				;                 Set primary slots info
	ld		e,a						; E=[P1|P1|P1|P1] Backup new slots

	; Set page #0 and 2 at the same secondary slot than page #1 one
	ld		a,(SLTSL)				; A=[~3|~2|~1|~0] Read secondary slots register of selected primary slot
	cpl								; A=[S3|S2|S1|S0] Reverses the bits
	ld		b,a						; B=[S3|S2|S1|S0] Backup secondary slot
	and		a,0b00001100			; A=[00|00|S1|00] Mask all pages secondary slots but P1
	ld		c,a						; C=[00|00|S1|00] Backup
	rrca							;                 A>>1
	rrca							; A=[00|00|00|S1] A>>1
	or		a,c						; A=[00|00|S1|S1] Merge
	ld		c,a						; C=[00|00|S1|S1] Backup
	add		a,a						;                 A<<1
	add		a,a						; A=[00|S1|S1|00] A<<1
	or		a,c						; A=[00|S1|S1|S1] Merge
	ld		c,a						; C=[00|S1|S1|S1] Backup
	ld		a,b						; A=[S3|S2|S1|S0] Restore primary slots info
	and		a,0b11000000			; A=[S3|00|00|00] Mask all pages slots but P0
	or		a,c						; A=[S3|S1|S1|S0] Merge original P0 and P1 in all other page
	ld		(SLTSL),a				;                 Set secondary slot info

	; Restore initial Page 3 slot
	ld		a,d						; A=[P3|P2|P1|P0] Restore initiale primary slots
	and		a,0b11000000			; A=[P3|00|00|00] Keep page #3 primary slot
	ld		c,a						; C=[P3|00|00|00] Backup
	ld		a,e						; A=[P1|P1|P1|P1] Restore new primary slots
	and		a,0b00111111			; A=[00|P1|P1|P1] Keep all pages but page #3
	or		a,c						; A=[P3|P1|P1|P1] Merge
	out		(PPI_A),a				;                 Set primary slots info
