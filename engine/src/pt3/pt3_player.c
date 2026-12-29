// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// SDCC Vortex Tracker II PT3 player for MSX
// 
// Version: 1.1.4 (08/01/2021)
// Architecture: MSX
// Format: C Object (SDCC .rel)
// Programming language: C and Z80 assembler
// 
// Authors:
//  - Vortex Tracker II v1.0 PT3 player for ZX Spectrum by S.V.Bulba 
//    <vorobey@mail.khstu.ru> http://bulba.at.kz
//  - (09-Jan-05) Adapted to MSX by Alfonso D. C. aka Dioniso 
//    <dioniso072@yahoo.es>
//  - Arrangements for MSX ROM: MSXKun/Paxanga soft > 
//    http://paxangasoft.retroinvaders.com/
//  - asMSX version: SapphiRe > http://www.z80st.es/
//  - Adapted to SDCC: mvac7/303bcn > <mvac7303b@gmail.com>
// 
// Description:
//   Adaptation of the Vortex Tracker II PT3 Player for MSX to be used in 
//   software development in C (SDCC). 
//   
// History of versions:
//  - 1.1.4 (08/01/2021)>PT3_Init and Bug #11 in loop
//  - 1.1.3 (05/01/2021) PT3state, PT3_Loop, PT3_Pause and PT3_Resume
//  - 1.1.2 (04/01/2021) assignment of frequency table memory address to NoteTable 
//  - 1.1 (28/05/2019) Adaptation to SDCC of asMSX version by SapphiRe.
//  - 1.0 (21/10/2016) Adaptation to SDCC of the ROM version by Kun.
//-----------------------------------------------------------------------------
// Dioniso version:
//  - No version detection (just for Vortex Tracker II and PT3.5).
//  - No frequency table decompression (default is number 2). 
//    Coger tabla segun quiera, en fichero aparte
//  - No volume table decompression (Vortex Tracker II/PT3.5 volume table used).
// 
// msxKun version:
//  - Usable desde ROM (solo tiene en RAM area de trabajo, lo minimo posible).
// 
// SapphiRe version:
//  This version of the replayer uses a fixed volume and note table, if you need a 
//  different note table you can copy it from TABLES.TXT file, distributed with the
//  original PT3 distribution. This version also allows the use of PT3 commands.
// 
//  PLAY and PSG WRITE routines seperated to allow independent calls
// 
// mvac7 version:
//  Adaptation to C (SDCC) of the SapphiRe version.
//─────────────────────────────────────────────────────────────────────────────
#include "pt3_player.h"
#include "asm.h"

//VARS:
u8  ChanA[CHNPRM_Size];
u8  ChanB[CHNPRM_Size];
u8  ChanC[CHNPRM_Size];			

u8  DelyCnt;
u16 CurESld;		
u8  CurEDel;

//Ns_Base_AddToNs:
u8  Ns_Base;		
u8  AddToNs;		

//AYREGS::
u8  PT3_Regs[14];
#define AYREGS PT3_Regs
u16 EnvBase;
u8  VAR0END[240];

u8  PT3_State;			// Before called PT3_SETUP
//	x	x	LR	LE	MC	MB	MA	PLY
//	7	6	5	4	3	2	1	0	
//			│	│	│	│	│	└── Play Enable
//			│	│	│	│	└────── Mute Channel A [EXTRA]
//			│	│	│	└────────── Mute Channel B [EXTRA]
//			│	│	└────────────── Mute Channel C [EXTRA]
//			│	└────────────────── Loop Enable
//			└────────────────────── Loop Reached [EXTRA]
         
u16 PT3_ModAddr;		// Song data address
u16 PT3_CrPsPtr;		// Cursor position in pattern
u16 PT3_SamPtrs;		// Sample info?
u16 PT3_OrnPtrs;		// Ornament pattern

u16 PT3_PDSP;			// Stack pointer backup
u16 PT3_CSP;			// Stack pointer backup
u16 PT3_PSP;			// Stack pointer backup
  
u8  PT3_PrNote;			//
u16 PT3_PrSlide;		//
  
u16 PT3_AdInPtA;		// Play data pattern
u16 PT3_AdInPtB;		// Play data
u16 PT3_AdInPtC;		// Play data
  
u16 PT3_LPosPtr;		// Position Ptr?
u16 PT3_PatsPtr;		// Pat Ptr

u8  PT3_Delay;			// Delay
u8  PT3_AddToEn;		// Envelope data (No scale as it does not use Envs??)
u8  PT3_Env_Del;		// Envelope data (idem)
u16 PT3_ESldAdd;		// Envelope data (idem)

const void* PT3_NoteTable;    // note table memory address

#if (PT3_EXTRA)

// Cursor position in pattern at start
u16 PT3_SrtCrPsPtr;

void EmptyCB() {}

// Finish callback
callback PT3_Finish = EmptyCB;


#endif // (PT3_EXTRA)

	
//-----------------------------------------------------------------------------
//
// FUNCTIONS PROTOTYPE
//
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// Initialize the PT3 player
__NAKED void PT3_Init()
{
	__asm
		ld HL,0x11
		ld D,H
		ld E,H
		ld IY,+VAR0END	// _VT_ + 16
		ld B,15
	INITV1:
		push HL
		add HL,DE
		ex DE,HL
		sbc HL,HL
		ld C,B
		ld B,16
	INITV2:
		ld A,L
		rla
		ld A,H
		adc A,0
		ld (IY),A
		inc IY
		add HL,DE
		djnz INITV2
		pop HL
		ld A,E
		cp 0x77
		jr NZ,INITV3
		inc E
	INITV3:
		ld B,C
		djnz INITV1
	InitClearRegs:
		xor A
		ld (PT3_State),A	// Reset PT3_State
		ld HL,+AYREGS
		ld DE,+AYREGS + 1
		ld BC,13
		ld (HL),A
		ldir	// Reset PT3_Regs
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Initialize a given song to make it ready to playback
// @param		songAddr	Start address of the data
//							If PT3_SKIP_HEADER is set, this address must be header address + 100 (if the data are not troncated)
__NAKED void PT3_InitSong(const void* songAddr)
{
	// songAddr: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld l,(iy+2)
		ld h,(iy+3)	// songAddr
#if (PT3_SKIP_HEADER)
		ld DE,-100
		add HL,DE
#endif
		ld (PT3_ModAddr),HL	// _PT3_ModAddr = songAddr
		ex DE,HL	// DE = songAddr
		ld HL,100
		add HL,DE
		ld A,(HL)
		ld (PT3_Delay),A	// _PT3_Delay = [songAddr + 100]
		ld HL,105
		add HL,DE
		ld (PT3_SamPtrs),HL	// _PT3_SamPtrs = songAddr + 105
		ld HL,169
		add HL,DE
		ld (PT3_OrnPtrs),HL	// _PT3_OrnPtrs = songAddr + 169
		ld HL,200
		add HL,DE
		ld (PT3_CrPsPtr),HL	// _PT3_CrPsPtr = songAddr + 200
#if (PT3_EXTRA)
		ld (PT3_SrtCrPsPtr),HL	// Backup startup value
#endif
		ld IY,(PT3_ModAddr)	// IY = songAddr
		ld B,0
		ld C,(IY+102)	// BC = [songAddr + 102]
		ld HL,201
		add HL,DE
		add HL,BC
		ld (PT3_LPosPtr),HL	// _PT3_LPosPtr = songAddr + 201 + BC
		ld B,(IY+104)
		ld C,(IY+103)	// BC = [songAddr + 104 | songAddr + 103]
		ex DE,HL	// HL = songAddr
		add HL,BC
		ld (PT3_PatsPtr),HL	// _PT3_PatsPtr  = songAddr + BC
		// Initialize PT3 Variables
		xor A
		ld HL,+ChanA	// VARS
		ld (HL),A
		ld DE,+ChanA + 1	// VARS+1
		ld BC,+VAR0END - ChanA -1	// AYREGS - _ChanA -1
		ldir
		inc A
		ld (DelyCnt),A
		ld HL,0xF001	// H - CHNPRM_Volume, L - CHNPRM_NtSkCn
		ld (ChanA + CHNPRM_NtSkCn),HL
		ld (ChanB + CHNPRM_NtSkCn),HL
		ld (ChanC + CHNPRM_NtSkCn),HL
		ld HL,+EMPTYSAMORN
		ld (PT3_AdInPtA),HL	// ptr to zero  // # chg
		ld (ChanA + CHNPRM_OrnPtr),HL	// ornament 0 is "0,1,0"
		ld (ChanB + CHNPRM_OrnPtr),HL	// in all versions from
		ld (ChanC + CHNPRM_OrnPtr),HL	// 3.xx to 3.6x and VTII
		ld (ChanA + CHNPRM_SamPtr),HL	// S1 There is no default
		ld (ChanB + CHNPRM_SamPtr),HL	// S2 sample in PT3, so, you
		ld (ChanC + CHNPRM_SamPtr),HL	// S3 can comment S1,2,3// see
		// also EMPTYSAMORN comment
		// Autoplay
#if (PT3_AUTOPLAY)
		jp PT3_Resume
		// xor		A
		// ld		HL, #_PT3_State
		// ld		(HL), A
		// set		0, (HL)
#endif
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Pause song playback
__NAKED void PT3_Pause()
{
	__asm
		ld HL,+PT3_State
		res 0,(HL)	// Reset Play flag (stop the music)
		jp PT3_Silence
	__endasm;
}

//-----------------------------------------------------------------------------
// Resume song playback
__NAKED void PT3_Resume()
{
	__asm
		ld HL,+PT3_State
		set 0,(HL)	// Set Play flag (play the music)
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Change state of playback loop
// @param		loop		Either loop or not (TRUE: do loop; FALSE: don't loop)
__NAKED void PT3_SetLoop(u8 loop)
{
	// loop: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// loop
		ld HL,+PT3_State
		or A
		jr NZ,LoopON
		res 4,(HL)	// Reset Loop flag
		ret
	LoopON:
		set 4,(HL)	// Set Loop flag
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Silence the PSG
__NAKED void PT3_Silence()
{
	__asm
		xor A
		ld (AYREGS + PSG_REG_AMP_A),A
		ld (AYREGS + PSG_REG_AMP_B),A
		ld (AYREGS + PSG_REG_AMP_C),A
		jp PT3_UpdatePSG	// ROUT_A0
	__endasm;
}

//-----------------------------------------------------------------------------
// Send data to PSG registers
// @note					Must be executed on each V-Blank interruption
__NAKED void PT3_UpdatePSG()
{
	__asm
#if (PT3_EXTRA)
		// Handle mute flags
		ld HL,+PT3_State
		xor A
	UpdatePSGMuteA:
		bit 1,(HL)
		jp z,UpdatePSGMuteB
		ld (AYREGS + PSG_REG_AMP_A),A
	UpdatePSGMuteB:
		bit 2,(HL)
		jp z,UpdatePSGMuteC
		ld (AYREGS + PSG_REG_AMP_B),A
	UpdatePSGMuteC:
		bit 3,(HL)
		jp z,UpdatePSGMuteEnd
		ld (AYREGS + PSG_REG_AMP_C),A
	UpdatePSGMuteEnd:
#endif
		// Update mixer register wanted value with I/O 2-bits from the current mixer register value
		ld A,(AYREGS + PSG_REG_MIXER)
		and 0b00111111
		ld B,A
		ld A,+PSG_REG_MIXER
		out (PSG_PORT_REG),A
		in A,(PSG_PORT_READ)
		and 0b11000000
		or B
		ld (AYREGS + PSG_REG_MIXER),A
		// Registers value copy loop (528 T-States)
		ld HL,+AYREGS	// 11	Data to copy to PSG registers
		ld C,+PSG_PORT_WRITE	// 8	Setup outi register
		xor A	// 5	Initialize register number
		// R#0-12
		.rept 13
		out (PSG_PORT_REG),A	// 12	port_reg <- reg_num
		outi	// 18	port_data <- data[i++]
		inc A	// 5
		.endr
		// R#13
		out (PSG_PORT_REG),A	// 12	port_reg <- reg_num
		ld A,(HL)	// 8
		and A	// 5
		ret M	// 12	don't copy R#13 if value is negative
		out (PSG_PORT_WRITE),A	// 12	port_data <- data[i]
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Decode a frame from PT3 song
__NAKED void PT3_Decode()
{
	__asm
		di
		call decode_start
		ei
		ret
	decode_start:
		ld HL,+PT3_State	// Check bit #1 of PT3_State to know if music is playing
		bit 0,(HL)
		ret Z
		xor A
		ld (PT3_AddToEn),A	// PT3_AddToEn = 0
		ld (AYREGS + PSG_REG_MIXER),A	// PSG_REG_MIXER = 0
		dec A
		ld (AYREGS + PSG_REG_SHAPE),A	// PSG_REG_SHAPE = 0xFF
		ld HL,+DelyCnt
		dec (HL)
		jp NZ,PL2
		ld HL,+ChanA + CHNPRM_NtSkCn
		dec (HL)
		jr NZ,PL1B
		ld BC,(PT3_AdInPtA)
		ld A,(BC)
		and A
		jr NZ,PL1A
		ld D,A
		ld (Ns_Base),A
		ld HL,(PT3_CrPsPtr)
		inc HL
		ld A,(HL)
		inc A
		jr NZ,PLNLP
		call DecodeCheckLoop
		ld HL,(PT3_LPosPtr)
		ld A,(HL)
		inc A
	PLNLP:
		ld (PT3_CrPsPtr),HL
		dec A
		add A,A
		ld E,A
		rl D
		ld HL,(PT3_PatsPtr)
		add HL,DE
		ld DE,(PT3_ModAddr)
		ld (PT3_PSP),SP
		ld SP,HL
		pop HL
		add HL,DE
		ld B,H
		ld C,L
		pop HL
		add HL,DE
		ld (PT3_AdInPtB),HL
		pop HL
		add HL,DE
		ld (PT3_AdInPtC),HL
		ld SP,(PT3_PSP)
	PL1A:
		ld IY,+ChanA + 12
		call PTDECOD
		ld (PT3_AdInPtA),BC
	PL1B:
		ld HL,+ChanB + CHNPRM_NtSkCn
		dec (HL)
		jr NZ,PL1C
		ld IY,+ChanB + 12
		ld BC,(PT3_AdInPtB)
		call PTDECOD
		ld (PT3_AdInPtB),BC
	PL1C:
		ld HL,+ChanC + CHNPRM_NtSkCn
		dec (HL)
		jr NZ,PL1D
		ld IY,+ChanC + 12
		ld BC,(PT3_AdInPtC)
		call PTDECOD
		ld (PT3_AdInPtC),BC
	PL1D:
		ld A,(PT3_Delay)
		ld (DelyCnt),A
	PL2:
		ld IY,+ChanA
		ld HL,(AYREGS + PSG_REG_TONE_A)
		call CHREGS
		ld (AYREGS + PSG_REG_TONE_A),HL	// Set Tone A
		ld A,(AYREGS + PSG_REG_AMP_C)
		ld (AYREGS + PSG_REG_AMP_A),A	// Set Volume A
		ld IY,+ChanB
		ld HL,(AYREGS + PSG_REG_TONE_B)
		call CHREGS
		ld (AYREGS + PSG_REG_TONE_B),HL	// Set Tone B
		ld A,(AYREGS + PSG_REG_AMP_C)
		ld (AYREGS + PSG_REG_AMP_B),A	// Set Volume B
		ld IY,+ChanC
		ld HL,(AYREGS + PSG_REG_TONE_C)
		call CHREGS
		ld (AYREGS + PSG_REG_TONE_C),HL	// Set Tone C
		ld HL,(Ns_Base)	// Ns_Base_AddToNs
		ld A,H
		add A,L
		ld (AYREGS + PSG_REG_NOISE),A	// Set Noise
		ld A,(PT3_AddToEn)
		ld E,A
		add A,A
		sbc A,A
		ld D,A
		ld HL,(EnvBase)
		add HL,DE
		ld DE,(CurESld)
		add HL,DE
		ld (AYREGS + PSG_REG_ENV),HL
		xor A
		ld HL,+CurEDel
		or (HL)
		ret Z
		dec (HL)
		ret NZ
		ld A,(PT3_Env_Del)
		ld (HL),A
		ld HL,(PT3_ESldAdd)
		add HL,DE
		ld (CurESld),HL
		// LD   HL,#_PT3_State
		// BIT  0,(HL)   // pause mode
		// JP   Z,_PT3_Silence
		ret
		// Check if loop flag is set or stop the music
	DecodeCheckLoop:
#if (PT3_EXTRA)
		ld HL,(PT3_Finish)
		call PT3_CALL_HL
#endif
		ld HL,+PT3_State
#if (PT3_EXTRA)
		set 5,(HL)	// Set the loop control flag (bit #5)
#endif
		bit 4,(HL)	// Check Loop flag (bit #4)
		ret NZ
		// No loop: stop the song
		// remove the lock if finished the song. Bug #11
		pop HL
		ld HL,+DelyCnt
		inc (HL)
		ld HL,+ChanA + CHNPRM_NtSkCn
		inc (HL)
		jp PT3_Pause
	PD_OrSm:
		ld (IY+-12 + CHNPRM_Env_En),0
		call SETORN
		ld A,(BC)
		inc BC
		rrca
	PD_SAM:
		add A,A
	PD_SAM_:
		ld E,A
		ld D,0
		ld HL,(PT3_SamPtrs)
		add HL,DE
		ld E,(HL)
		inc HL
		ld D,(HL)
		ld HL,(PT3_ModAddr)
		add HL,DE
		ld (IY+-12 + CHNPRM_SamPtr),L
		ld (IY+-12 + CHNPRM_SamPtr + 1),H
		jr PD_LOOP
	PD_VOL:
		rlca
		rlca
		rlca
		rlca
		ld (IY+-12 + CHNPRM_Volume),A
		jr PD_LP2
	PD_EOff:
		ld (IY+-12 + CHNPRM_Env_En),A
		ld (IY+-12 + CHNPRM_PsInOr),A
		jr PD_LP2
	PD_SorE:
		dec A
		jr NZ,PD_ENV
		ld A,(BC)
		inc BC
		ld (IY+-12 + CHNPRM_NNtSkp),A
		jr PD_LP2
	PD_ENV:
		call SETENV
		jr PD_LP2
	PD_ORN:
		call SETORN
		jr PD_LOOP
	PD_ESAM:
		ld (IY+-12 + CHNPRM_Env_En),A
		ld (IY+-12 + CHNPRM_PsInOr),A
		call NZ,SETENV
		ld A,(BC)
		inc BC
		jr PD_SAM_
	PTDECOD:
		ld A,(IY+-12 + CHNPRM_Note)
		ld (PT3_PrNote),A	// LD   (#PrNote + 1),A
		ld L,(IY+CHNPRM_CrTnSl-12)
		ld H,(IY+CHNPRM_CrTnSl + 1-12)
		ld (PT3_PrSlide),HL
	PD_LOOP:
		ld DE,0x2010
	PD_LP2:
		ld A,(BC)
		inc BC
		add A,E
		jr C,PD_OrSm
		add A,D
		jr Z,PD_FIN
		jr C,PD_SAM
		add A,E
		jr Z,PD_REL
		jr C,PD_VOL
		add A,E
		jr Z,PD_EOff
		jr C,PD_SorE
		add A,96
		jr C,PD_NOTE
		add A,E
		jr C,PD_ORN
		add A,D
		jr C,PD_NOIS
		add A,E
		jr C,PD_ESAM
		add A,A
		ld E,A
		ld HL,+(SPCCOMS + 0xDF20)	// LD HL,((SPCCOMS + $DF20) % 65536)
		// PUSH DE
		// LD   DE,#0xDF20
		// LD   HL,#SPCCOMS
		// ADD  HL,DE
		// POP  DE
		add HL,DE
		ld E,(HL)
		inc HL
		ld D,(HL)
		push DE
		jr PD_LOOP
	PD_NOIS:
		ld (Ns_Base),A
		jr PD_LP2
	PD_REL:
		res 0,(IY+-12 + CHNPRM_Flags)
		jr PD_RES
	PD_NOTE:
		ld (IY+-12 + CHNPRM_Note),A
		set 0,(IY+-12 + CHNPRM_Flags)
		xor A
	PD_RES:
		ld (PT3_PDSP),SP
		ld SP,IY
		ld H,A
		ld L,A
		push HL
		push HL
		push HL
		push HL
		push HL
		push HL
		ld SP,(PT3_PDSP)
	PD_FIN:
		ld A,(IY+-12 + CHNPRM_NNtSkp)
		ld (IY+-12 + CHNPRM_NtSkCn),A
		ret
	C_PORTM:
		res 2,(IY+-12 + CHNPRM_Flags)
		ld A,(BC)
		inc BC
		// SKIP PRECALCULATED TONE DELTA (BECAUSE
		// CANNOT BE RIGHT AFTER PT3 COMPILATION)
		inc BC
		inc BC
		ld (IY+-12 + CHNPRM_TnSlDl),A
		ld (IY+-12 + CHNPRM_TSlCnt),A
		ld DE,(PT3_NoteTable)
		ld A,(IY+-12 + CHNPRM_Note)
		ld (IY+-12 + CHNPRM_SlToNt),A
		add A,A
		ld L,A
		ld H,0
		add HL,DE
		ld A,(HL)
		inc HL
		ld H,(HL)
		ld L,A
		push HL
		ld A,(PT3_PrNote)	// <--- LD   A,#0x3E
		ld (IY+-12 + CHNPRM_Note),A
		add A,A
		ld L,A
		ld H,0
		add HL,DE
		ld E,(HL)
		inc HL
		ld D,(HL)
		pop HL
		sbc HL,DE
		ld (IY+-12 + CHNPRM_TnDelt),L
		ld (IY+-12 + CHNPRM_TnDelt + 1),H
		ld DE,(PT3_PrSlide)	// <--- change to Kun version
		ld (IY+-12 + CHNPRM_CrTnSl),E	// <---
		ld (IY+-12 + CHNPRM_CrTnSl + 1),D	// <---
		ld A,(BC)	// SIGNED TONE STEP
		inc BC
		ex af,af
		ld A,(BC)
		inc BC
		and A
		jr Z,NOSIG
		ex DE,HL
	NOSIG:
		sbc HL,DE
		jp P,SET_STP
		cpl
		ex af,af
		neg
		ex af,af
	SET_STP:
		ld (IY+-12 + CHNPRM_TSlStp + 1),A
		ex af,af
		ld (IY+-12 + CHNPRM_TSlStp),A
		ld (IY+-12 + CHNPRM_COnOff),0
		ret
	C_GLISS:
		set 2,(IY+-12 + CHNPRM_Flags)
		ld A,(BC)
		inc BC
		ld (IY+-12 + CHNPRM_TnSlDl),A
		ld (IY+-12 + CHNPRM_TSlCnt),A
		ld A,(BC)
		inc BC
		ex af,af
		ld A,(BC)
		inc BC
		jr SET_STP
	C_SMPOS:
		ld A,(BC)
		inc BC
		ld (IY+-12 + CHNPRM_PsInSm),A
		ret
	C_ORPOS:
		ld A,(BC)
		inc BC
		ld (IY+-12 + CHNPRM_PsInOr),A
		ret
	C_VIBRT:
		ld A,(BC)
		inc BC
		ld (IY+-12 + CHNPRM_OnOffD),A
		ld (IY+-12 + CHNPRM_COnOff),A
		ld A,(BC)
		inc BC
		ld (IY+-12 + CHNPRM_OffOnD),A
		xor A
		ld (IY+-12 + CHNPRM_TSlCnt),A
		ld (IY+-12 + CHNPRM_CrTnSl),A
		ld (IY+-12 + CHNPRM_CrTnSl + 1),A
		ret
	C_ENGLS:
		ld A,(BC)
		inc BC
		ld (PT3_Env_Del),A
		ld (CurEDel),A
		ld A,(BC)
		inc BC
		ld L,A
		ld A,(BC)
		inc BC
		ld H,A
		ld (PT3_ESldAdd),HL
		ret
	C_DELAY:
		ld A,(BC)
		inc BC
		ld (PT3_Delay),A
		ret
	SETENV:
		ld (IY+-12 + CHNPRM_Env_En),E
		ld (AYREGS + PSG_REG_SHAPE),A
		ld A,(BC)
		inc BC
		ld H,A
		ld A,(BC)
		inc BC
		ld L,A
		ld (EnvBase),HL
		xor A
		ld (IY+-12 + CHNPRM_PsInOr),A
		ld (CurEDel),A
		ld H,A
		ld L,A
		ld (CurESld),HL
	C_NOP:
		ret
	SETORN:
		add A,A
		ld E,A
		ld D,0
		ld (IY+-12 + CHNPRM_PsInOr),D
		ld HL,(PT3_OrnPtrs)
		add HL,DE
		ld E,(HL)
		inc HL
		ld D,(HL)
		ld HL,(PT3_ModAddr)
		add HL,DE
		ld (IY+-12 + CHNPRM_OrnPtr),L
		ld (IY+-12 + CHNPRM_OrnPtr + 1),H
		ret
		// -------------------------------------------------------------------------------
		// ALL 16 ADDRESSES TO PROTECT FROM BROKEN PT3 MODULES
	SPCCOMS:
		.dw C_NOP	// ## CHECK THAT IT IS NOT AUTOMODIF
		.dw C_GLISS	// (nothing seems to touch it)
		.dw C_PORTM
		.dw C_SMPOS
		.dw C_ORPOS
		.dw C_VIBRT
		.dw C_NOP
		.dw C_NOP
		.dw C_ENGLS
		.dw C_DELAY
		.dw C_NOP
		.dw C_NOP
		.dw C_NOP
		.dw C_NOP
		.dw C_NOP
		.dw C_NOP
	CHREGS:
		xor A
		ld (AYREGS + PSG_REG_AMP_C),A	// Set Volume C
		bit 0,(IY+CHNPRM_Flags)
		push HL
		jp Z,CH_EXIT
		ld (PT3_CSP),sp
		ld L,(IY+CHNPRM_OrnPtr)
		ld H,(IY+CHNPRM_OrnPtr + 1)
		ld SP,HL
		pop DE
		ld H,A
		ld A,(IY+CHNPRM_PsInOr)
		ld L,A
		add HL,SP
		inc A
		cp D
		jr C,CH_ORPS
		ld A,E
	CH_ORPS:
		ld (IY+CHNPRM_PsInOr),A
		ld A,(IY+CHNPRM_Note)
		add A,(HL)
		jp P,CH_NTP
		xor A
	CH_NTP:
		cp 96
		jr C,CH_NOK
		ld A,95
	CH_NOK:
		add A,A
		ex af,af
		ld L,(IY+CHNPRM_SamPtr)
		ld H,(IY+CHNPRM_SamPtr + 1)
		ld SP,HL
		pop DE
		ld H,0
		ld A,(IY+CHNPRM_PsInSm)
		ld B,A
		add A,A
		add A,A
		ld L,A
		add HL,SP
		ld SP,HL
		ld A,B
		inc A
		cp D
		jr C,CH_SMPS
		ld A,E
	CH_SMPS:
		ld (IY+CHNPRM_PsInSm),A
		pop BC
		pop HL
		ld E,(IY+CHNPRM_TnAcc)
		ld D,(IY+CHNPRM_TnAcc + 1)
		add HL,DE
		bit 6,B
		jr Z,CH_NOAC
		ld (IY+CHNPRM_TnAcc),L
		ld (IY+CHNPRM_TnAcc + 1),H
	CH_NOAC:
		ex DE,HL
		ex af,af
		ld L,A
		ld H,0
		ld SP,(PT3_NoteTable)
		add HL,SP
		ld SP,HL
		pop HL
		add HL,DE
		ld E,(IY+CHNPRM_CrTnSl)
		ld D,(IY+CHNPRM_CrTnSl + 1)
		add HL,DE
		ld SP,(PT3_CSP)
		ex (SP),HL
		xor A
		or (IY+CHNPRM_TSlCnt)
		jr Z,CH_AMP
		dec (IY+CHNPRM_TSlCnt)
		jr NZ,CH_AMP
		ld A,(IY+CHNPRM_TnSlDl)
		ld (IY+CHNPRM_TSlCnt),A
		ld L,(IY+CHNPRM_TSlStp)
		ld H,(IY+CHNPRM_TSlStp + 1)
		ld A,H
		add HL,DE
		ld (IY+CHNPRM_CrTnSl),L
		ld (IY+CHNPRM_CrTnSl + 1),H
		bit 2,(IY+CHNPRM_Flags)
		jr NZ,CH_AMP
		ld E,(IY+CHNPRM_TnDelt)
		ld D,(IY+CHNPRM_TnDelt + 1)
		and A
		jr Z,CH_STPP
		ex DE,HL
	CH_STPP:
		sbc HL,DE
		jp M,CH_AMP
		ld A,(IY+CHNPRM_SlToNt)
		ld (IY+CHNPRM_Note),A
		xor A
		ld (IY+CHNPRM_TSlCnt),A
		ld (IY+CHNPRM_CrTnSl),A
		ld (IY+CHNPRM_CrTnSl + 1),A
	CH_AMP:
		ld A,(IY+CHNPRM_CrAmSl)
		bit 7,C
		jr Z,CH_NOAM
		bit 6,C
		jr Z,CH_AMIN
		cp 15
		jr Z,CH_NOAM
		inc A
		jr CH_SVAM
	CH_AMIN:
		cp -15
		jr Z,CH_NOAM
		dec A
	CH_SVAM:
		ld (IY+CHNPRM_CrAmSl),A
	CH_NOAM:
		ld L,A
		ld A,B
		and 15
		add A,L
		jp P,CH_APOS
		xor A
	CH_APOS:
		cp 16
		jr C,CH_VOL
		ld A,15
	CH_VOL:
		or (IY+CHNPRM_Volume)
		ld L,A
		ld H,0
		ld DE,+AYREGS	// _VT_
		add HL,DE
		ld A,(HL)
	CH_ENV:
		bit 0,C
		jr NZ,CH_NOEN
		or (IY+CHNPRM_Env_En)
	CH_NOEN:
		ld (AYREGS + PSG_REG_AMP_C),A	// Set volume C
		bit 7,B
		ld A,C
		jr Z,NO_ENSL
		rla
		rla
		sra A
		sra A
		sra A
		add A,(IY+CHNPRM_CrEnSl)	// SEE COMMENT BELOW
		bit 5,B
		jr Z,NO_ENAC
		ld (IY+CHNPRM_CrEnSl),A
	NO_ENAC:
		ld HL,+PT3_AddToEn
		add A,(HL)	// BUG IN PT3 - NEED WORD HERE.
		// FIX IT IN NEXT VERSION?
		ld (HL),A
		jr CH_MIX
	NO_ENSL:
		rra
		add A,(IY+CHNPRM_CrNsSl)
		ld (AddToNs),A
		bit 5,B
		jr Z,CH_MIX
		ld (IY+CHNPRM_CrNsSl),A
	CH_MIX:
		ld A,B
		rra
		and 0x48
	CH_EXIT:
		ld HL,+AYREGS + PSG_REG_MIXER
		or (HL)
		rrca
		ld (HL),A
		pop HL
		xor A
		or (IY+CHNPRM_COnOff)
		ret Z
		dec (IY+CHNPRM_COnOff)
		ret NZ
		xor (IY+CHNPRM_Flags)
		ld (IY+CHNPRM_Flags),A
		rra
		ld A,(IY+CHNPRM_OnOffD)
		jr C,CH_ONDL
		ld A,(IY+CHNPRM_OffOnD)
	CH_ONDL:
		ld (IY+CHNPRM_COnOff),A
		ret
	PT3_CALL_HL:
		jp (hl)
		// ------------------------------------------------------------------------------- DATAS
	EMPTYSAMORN:
		.db 0,1,0,0x90
		// delete $90 if you dont need default sample  // # pongo el 0 aqui
	__endasm;
}
// ----------------------------------------------------------------------------- END

