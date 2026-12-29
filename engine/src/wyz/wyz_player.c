// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │  ▄▄ ▄ ▄▄ ▄ ▄▄▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██ █ ▀█▄▀  ▄█▀
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▀█▀█  ██  ██▄▄
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// WYZ player module
//
// Authors: 
// - MSX PSG proPLAYER V0.3 by WYZ 09.03.2016 https://sites.google.com/site/wyzplayer/home
// - Adapted to SDCC: mvac7/303bcn > <mvac7303b@gmail.com>
//─────────────────────────────────────────────────────────────────────────────

//-----------------------------------------------------------------------------
// INCLUDES
//-----------------------------------------------------------------------------
#include "wyz_player.h"
#include "asm.h"

/* =============================================================================
 SDCC WYZ player for MSX
 Version: 1.3 (14/06/2021)
 Author: MSX PSG proPLAYER v0.3 (09.03.2016) by WYZ/Iggy Rock
         Adapted to SDCC: mvac7/303bcn > <mvac7303b@gmail.com>
 Architecture: MSX
 Format: C Object (SDCC .rel)
 Programming language: Assembler and C (SDCC)
 WEB: https://sites.google.com/site/wyzplayer/home
      http://www.cpcwiki.eu/index.php/WYZTracker
      
 Description:
 Adaptation of the WYZ music player for programming in C with the SDCC compiler.
 
 History of versions:
 - 1.3 (14/06/2021) Add WYZ_IsFinished function
 - 1.2 (15/02/2021) same function names in music libraries
 - 1.1 (18/01/2021) same nomenclature for function names on WYZ and Vortex 
                     players #3
 - 1.0 (28/4/2019) 
 - 0.9 (27/4/2013)
============================================================================= */

//-----------------------------------------------------------------------------
// DEFINES
//-----------------------------------------------------------------------------

//Internal AY
#define AY0index 0xA0
#define AY0write 0xA1
#define AY0read  0xA2

//External AY
/*
#define AY0index 0x10
#define AY0write 0x11
#define AY0read  0x12*/

// WYZ player status
// 7 6 5 4 3 2 1 0
// │     │   │ │ └── Song loaded?
// │     │   │ └──── Song playing?
// │     │   └────── SFX playing?
// │     └────────── Song looping?
// └──────────────── Song ended?
u8 g_WYZ_State;
u8 g_WYZ_Song;  // Number of the playing song 
u8 g_WYZ_Tempo; // Tempo

u8 TempoCount; // Tempo counter

u16 PointerA; // Channel A pointer
u16 PointerB; // Channel B pointer
u16 PointerC; // Channel C pointer

u16 CANAL_A; // Music starting address A
u16 CANAL_B; // Music starting address B
u16 CANAL_C; // Music starting address C

u16 PointerP_A; //DW PUNTERO PAUTA CANAL A
u16 PointerP_B; //DW PUNTERO PAUTA CANAL B
u16 PointerP_C; //DW PUNTERO PAUTA CANAL C

u16 PointerP_A0; //DW INI PUNTERO PAUTA CANAL A
u16 PointerP_B0; //DW INI PUNTERO PAUTA CANAL B
u16 PointerP_C0; //DW INI PUNTERO PAUTA CANAL C

u16 PointerP_DECA; // Decoder start pointer channel A
u16 PointerP_DECB; // Decoder start pointer channel B
u16 PointerP_DECC; // Decoder start pointer channel C

u16 PointerDECA; // Decoder pointer channel a
u16 PointerDECB; // Decoder pointer channel B
u16 PointerDECC; // Decoder pointer channel C

u8 REG_NOTA_A; // Registration of the note in the channel A
u8 VOL_INST_A; // Relative instrument volume of channel A
u8 REG_NOTA_B; // Registration of the note in the channel B
u8 VOL_INST_B; // Relative instrument volume of channel B
u8 REG_NOTA_C; // Registration of the note in the channel C
u8 VOL_INST_C; // Relative instrument volume of channel C

u16 PointerL_DECA; // Start pointer of the decoder loop channel A
u16 PointerL_DECB; // Start pointer of the decoder loop channel B
u16 PointerL_DECC; // Start pointer of the decoder loop channel C

// Rhythm effects channel - Masks another channel
u16 PointerP; // Channel pointer effects
u16 CANAL_P;  // Direction of onset of effects

u16 PointerP_DECP; // P-Channel decoder start pointer
u16 PointerDECP;   // P-Channel decoder pointer
u16 PointerL_DECP; // Decoder loop start pointer channel P

u16 SFX_L;   // Address buffer effects rhythm effects low register
u16 SFX_H;   // Address buffering rate effects high register
u16 SFX_V;   // Address buffer effects rhythm effects volume register
u16 SFX_MIX; // Address buffer effects rhythm effects mixer register

// Sound effects
u8 N_SONIDO;       // Sound number
u16 PointerSONIDO; // Pointer of the sound being played

// PSG RGISTERS BUFFER
u8 PSG_REG[16];
u8 AYREGS[16];  //PSG_REG_SEC

u8 ENVOLVENTE; // Shape of the envelope
// BIT 0	  : Frequency channel ON/OFF
// BIT 1-2  : Ratio 
// BIT 3-3  : Form
u8 ENVOLVENTE_BACK; // Backup of the envelope shape

u8 SOUND_BUFFER_A[0x10];
u8 SOUND_BUFFER_B[0x10];
u8 SOUND_BUFFER_C[0x10];
u8 SOUND_BUFFER_P[0x10];

// Songs index address
u16 SONG_TABLE;

// Instruments index address
u16 INST_TABLE;

// FXs index address 
u16 EFFECT_TABLE;

// Data of the frequencies of the notes
u16 NOTE_TABLE;

/*
u16 NOTE_TABLE[]={0,0,
1711,1614,1524,1438,1358,1281,1210,1142,1078,1017,
960,906,855,807,762,719,679,641,605,571,
539,509,480,453,428,404,381,360,339,320,
302,285,269,254,240,227,214,202,190,180,
170,160,151,143,135,127,120,113,107,101,
95,90,85,80,76,71,67,64,60,57};
*/

// Rhythm effect channel selector data table

u8 SELECT_CANAL_A[7]; // Assign values in the init
// DW	PSG_REG_SEC+0,PSG_REG_SEC+1,PSG_REG_SEC+8
// DB	10110001B

u8 SELECT_CANAL_B[7]; 
//	DW	PSG_REG_SEC+2,PSG_REG_SEC+3,PSG_REG_SEC+9
//  DB	10101010B

u8 SELECT_CANAL_C[7]; 
//	DW	PSG_REG_SEC+4,PSG_REG_SEC+5,PSG_REG_SEC+10
//  DB	10011100B

// TABLA_DATOS_CANAL_SFX:
//DW	SELECT_CANAL_A,SELECT_CANAL_B,SELECT_CANAL_C
u8 TABLA_DATOS_CANAL_SFX[6];

//-----------------------------------------------------------------------------
// Initialize the Player
__NAKED void WYZ_Initialize(u16 song, u16 inst, u16 fx, u16 freq)
{
	// song: (SP+2), inst: (SP+4), fx: (SP+6), freq: (SP+8)
	__asm
		push IX
		ld IX,0
		add IX,SP
		ld L,(IX+4)
		ld H,(IX+5)
		ld (SONG_TABLE),HL
		ld L,(IX+6)
		ld H,(IX+7)
		ld (INST_TABLE),HL
		ld L,(IX+8)
		ld H,(IX+9)
		ld (EFFECT_TABLE),HL
		ld L,(IX+10)
		ld H,(IX+11)
		ld (NOTE_TABLE),HL
		call WYZ_Pause	// PLAYER_OFF
		ld HL,+g_WYZ_State
		ld (HL),0x01	// Set state to Song loaded
		ld HL,+SOUND_BUFFER_A	// Reserve memory for sound buffering!!!!!
		ld (CANAL_A),HL
		ld HL,+SOUND_BUFFER_B
		ld (CANAL_B),HL
		ld HL,+SOUND_BUFFER_C
		ld (CANAL_C),HL
		ld HL,+SOUND_BUFFER_P
		ld (CANAL_P),HL
		// Rhythm effect channel selector data table
		// --- chan A
		ld HL,+AYREGS+PSG_REG_TONE_A
		ld (SELECT_CANAL_A),HL
		ld HL,+AYREGS+PSG_REG_TONE_A+1
		ld (SELECT_CANAL_A+2),HL
		ld HL,+AYREGS+PSG_REG_AMP_A
		ld (SELECT_CANAL_A+4),HL
		ld A,0b10110001
		ld (SELECT_CANAL_A+6),A
		// --- chan B
		ld HL,+AYREGS+PSG_REG_TONE_B
		ld (SELECT_CANAL_B),HL
		ld HL,+AYREGS+PSG_REG_TONE_B+1
		ld (SELECT_CANAL_B+2),HL
		ld HL,+AYREGS+PSG_REG_AMP_B
		ld (SELECT_CANAL_B+4),HL
		ld A,0b10101010
		ld (SELECT_CANAL_B+6),A
		// --- chan C
		ld HL,+AYREGS+PSG_REG_TONE_C
		ld (SELECT_CANAL_C),HL
		ld HL,+AYREGS+PSG_REG_TONE_C+1
		ld (SELECT_CANAL_C+2),HL
		ld HL,+AYREGS+PSG_REG_AMP_C
		ld (SELECT_CANAL_C+4),HL
		ld A,0b10011100
		ld (SELECT_CANAL_C+6),A
		// TABLA_DATOS_CANAL_SFX
		ld HL,+SELECT_CANAL_A
		ld (TABLA_DATOS_CANAL_SFX),HL
		ld HL,+SELECT_CANAL_B
		ld (TABLA_DATOS_CANAL_SFX+2),HL
		ld HL,+SELECT_CANAL_C
		ld (TABLA_DATOS_CANAL_SFX+4),HL
		pop IX
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Pause song playback
__NAKED void WYZ_Pause()
{
	__asm
		// xor		A
		// ld		[INTERR],A
		// ld		[FADE],A		// Only if there is a fade out
		ld HL,+g_WYZ_State
		res 1,(HL)	// Playing OFF
		// CLEAR_PSG_BUFFER:
		xor A
		ld HL,+PSG_REG
		ld DE,+PSG_REG+1
		ld BC,14
		ld (HL),A
		ldir
		ld A,0b10111000	// **** Just in case ****
		ld (PSG_REG+PSG_REG_MIXER),A
		ld HL,+PSG_REG
		ld DE,+AYREGS
		ld BC,14
		ldir
		jp WYZ_PlayAY
	__endasm;
}

//-----------------------------------------------------------------------------
// Resume song playback
__NAKED void WYZ_Resume()
{
	__asm
		ld HL,+g_WYZ_State
		set 1,(HL)	// Playing ON
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Indicates whether the song has finished playing
__NAKED bool WYZ_IsFinished()
{
	__asm
		xor A
		ld HL,+g_WYZ_State
		bit 7,(HL)
		jr Z,retPlayerEndState
		inc A
	retPlayerEndState:
		ld L,A
		ld l,a
		ld h,0
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Change loop mode
__NAKED void WYZ_SetLoop(bool loop)
{
	// loop: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// loop
		ld HL,+g_WYZ_State
		or A
		jr Z,resetLoop
	setLoop:
		set 4,(HL)	// Loop ON
		ret
	resetLoop:
		res 4,(HL)	// Loop OFF
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Play Sound Effect
__NAKED void WYZ_PlayFX(u8 numSound)
{
	// numSound: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// numSound
		// cp		8		// SFX speech
		// jp		Z, SLOOP
		ld HL,(EFFECT_TABLE)	// (v SDCC) HL,EFFECT_TABLE
		call EXT_WORD
		ld (PointerSONIDO),HL
		ld HL,+g_WYZ_State
		set 2,(HL)	// SFX ON
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Send data from AYREGS buffer to AY registers.
// Execute on each interruption of VBLANK
__NAKED void WYZ_PlayAY()
{
	__asm
		// Record register 7 of the AY38910 ----------------------------------------------
		// collects the last two bits for joysctick port control
		// and adds them to the value of the mixer bits
		ld A,(AYREGS+PSG_REG_MIXER)
		and 0b00111111
		ld B,A
		ld A,+PSG_REG_MIXER
		out (AY0index),A
		in A,(AY0read)
		and 0b11000000	// Mask to catch only the two bits of joys
		or B	// Add B
		ld (AYREGS+PSG_REG_MIXER),A
		// END register 7 ----------------------------------------------------------------
		// LD   A,(#_PSG_REG+PSG_REG_SHAPE)
		// AND  A			//ES CERO?
		// JR   Z,NO_BACKUP_ENVOLVENTE
		// LD   (#_ENVOLVENTE_BACK),A	//08.13 / GUARDA LA ENVOLVENTE EN EL BACKUP
	NO_BACKUP_ENVOLVENTE:
		xor A
		ld C,+AY0index	// 0xA0
		ld HL,+AYREGS
	playAYLoop:
		out (C),A
		inc C
		outi
		dec C
		inc A
		cp 13
		jr NZ,playAYLoop
		out (C),A
		ld A,(HL)
		and A
		ret Z
		inc C
		out (C),A
		ld (ENVOLVENTE_BACK),A
		xor A
		ld (AYREGS+PSG_REG_SHAPE),A
		ld (PSG_REG+PSG_REG_SHAPE),A
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Initialize song
__NAKED void WYZ_PlaySong(u8 numSong, bool loop)
{
	// numSong: (SP+2), loop: (SP+4)
	__asm
		push IX
		ld IX,0
		add IX,SP
		ld A,(IX+6)	// loop
		call WYZ_SetLoop
		ld A,(IX+4)
		call loadSong
		pop IX
		ret
		// LOAD A SONG
		// IN:[A]=Song number
	loadSong:
		ld (g_WYZ_Song),A	// N° A
		ld HL,+g_WYZ_State	// Song	state
		set 1,(HL)	// Set song playing ON
		res 7,(HL)	// Set song ended OFF
		// DECODE SONG
		// IN-> g_WYZ_State 0 ON
		// g_WYZ_Song
		// LOAD SONG YES/NO
	decodeSong:
		ld A,(g_WYZ_Song)
		// READ SONG HEADER
		// BYTE 0=g_WYZ_Tempo
		ld HL,(SONG_TABLE)	// (v SDCC) HL,_SONG_TABLE
		call EXT_WORD
		ld A,(HL)
		ld (g_WYZ_Tempo),A
		dec A
		ld (TempoCount),A
		// HEADER BYTE 1
		// [-|-|-|-|  3-1 | 0  ]
		// [-|-|-|-|FX CHN|LOOP]
		inc HL	// LOOP 1=ON/0=OFF?
		ld A,(HL)
		// bit		0, A
		// jr		Z, NPTJP0
		// push		HL
		// ld		HL, #_g_WYZ_State
		// set		4, (HL)
		// pop		HL
		// Selection of the rhythm effect channel
	NPTJP0:
		and 0b00000110
		rra
		push HL
		ld HL,+TABLA_DATOS_CANAL_SFX
		call EXT_WORD
		push HL
		pop IX
		ld E,(IX+0)
		ld D,(IX+1)
		ld (SFX_L),DE
		ld E,(IX+2)
		ld D,(IX+3)
		ld (SFX_H),DE
		ld E,(IX+4)
		ld D,(IX+5)
		ld (SFX_V),DE
		ld A,(IX+6)
		ld (SFX_MIX),A
		pop HL
		inc HL	// 2 bytes reserved
		inc HL
		inc HL
		// Search and save start of channels in the mus module (Optimize)
		push HL	// IX start offsets loop per canal
		pop IX
		ld DE,0x0008	// To start of channel A
		add HL,DE
		ld (PointerP_DECA),HL	// Saves channel start pointer
		ld E,(IX)
		ld D,(IX+1)
		add HL,DE
		ld (PointerL_DECA),HL	// Saves pointer start loop
		call BGICMODBC1
		ld (PointerP_DECB),HL
		ld E,(IX+2)
		ld D,(IX+3)
		add HL,DE
		ld (PointerL_DECB),HL
		call BGICMODBC1
		ld (PointerP_DECC),HL
		ld E,(IX+4)
		ld D,(IX+5)
		add HL,DE
		ld (PointerL_DECC),HL
		call BGICMODBC1
		ld (PointerP_DECP),HL
		ld E,(IX+6)
		ld D,(IX+7)
		add HL,DE
		ld (PointerL_DECP),HL
		// Read data from the notes
		// [|][|||||] LONGITUD\NOTA
	INIT_DECODER:
		ld DE,(CANAL_A)
		ld (PointerA),DE
		ld HL,(PointerP_DECA)
		call DECODE_CANAL	// Canal A
		ld (PointerDECA),HL
		ld DE,(CANAL_B)
		ld (PointerB),DE
		ld HL,(PointerP_DECB)
		call DECODE_CANAL	// Canal B
		ld (PointerDECB),HL
		ld DE,(CANAL_C)
		ld (PointerC),DE
		ld HL,(PointerP_DECC)
		call DECODE_CANAL	// Canal C
		ld (PointerDECC),HL
		ld DE,(CANAL_P)
		ld (PointerP),DE
		ld HL,(PointerP_DECP)
		call DECODE_CANAL	// Canal P (FX)
		ld (PointerDECP),HL
		ret
		// Search channel start
	BGICMODBC1:
		xor A	// Search for byte 0
		ld E,0x3F	// Instrument code 0
		ld B,0xFF	// The module must have a length of less than $FF00... o_O!
		cpir
		dec HL
		dec HL
		ld A,E	// Is instrument 0?
		cp (HL)
		inc HL
		inc HL
		jr Z,BGICMODBC1
		dec HL
		dec HL
		dec HL
		ld A,E	// Is volume 0?
		cp (HL)
		inc HL
		inc HL
		inc HL
		jr Z,BGICMODBC1
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Process the next step in the song sequence 
__NAKED void WYZ_Decode()
{
	__asm
	INICIO:
		push IX
		// call	ROUT
		// call	MIXER
		ld HL,+PSG_REG
		ld DE,+AYREGS
		ld BC,14
		ldir
		call REPRODUCE_SONIDO
		call PLAY
		pop IX
		ret
		// Plays sound effects
	REPRODUCE_SONIDO:
		ld HL,+g_WYZ_State
		bit 2,(HL)	// Is the effect activated?
		ret Z
		ld HL,(PointerSONIDO)
		ld A,(HL)
		cp 0xFF
		jr Z,FIN_SONIDO
		ld DE,(SFX_L)
		ld (DE),A
		inc HL
		ld A,(HL)
		rrca
		rrca
		rrca
		rrca
		and 0b00001111
		ld DE,(SFX_H)
		ld (DE),A
		ld A,(HL)
		and 0b00001111
		ld DE,(SFX_V)
		ld (DE),A
		inc HL
		ld A,(HL)
		ld B,A
		bit 7,A	// Most siginificant bit active surroundings
		jr Z,NO_ENVOLVENTES_SONIDO
		ld A,0x12
		ld (DE),A
		inc HL
		ld A,(HL)
		ld (AYREGS+PSG_REG_ENV),A
		inc HL
		ld A,(HL)
		ld (AYREGS+PSG_REG_ENV+1),A
		inc HL
		ld A,(HL)
		cp 1
		jr Z,NO_ENVOLVENTES_SONIDO	// Does not write the envelope if its value is 1
		ld (AYREGS+PSG_REG_SHAPE),A
	NO_ENVOLVENTES_SONIDO:
		ld A,B
		res 7,A
		and A
		jr Z,NO_RUIDO
		ld (AYREGS+PSG_REG_NOISE),A
		ld A,(SFX_MIX)
		jr SI_RUIDO
	NO_RUIDO:
		xor A
		ld (AYREGS+PSG_REG_NOISE),A
		ld A,0b10111000
	SI_RUIDO:
		ld (AYREGS+PSG_REG_MIXER),A
		inc HL
		ld (PointerSONIDO),HL
		ret
	FIN_SONIDO:
		ld HL,+g_WYZ_State
		res 2,(HL)
		ld A,(ENVOLVENTE_BACK)	// NO RESTAURA LA ENVOLVENTE SI ES 0
		and A
		jr Z,FIN_NOPLAYER
		// xor  a
		ld (AYREGS+PSG_REG_SHAPE),A	// 08.13 RESTAURA LA ENVOLVENTE TRAS EL SFX
	FIN_NOPLAYER:
		ld A,0b10111000
		ld (AYREGS+PSG_REG_MIXER),A
		ret
	PLAY:
		ld HL,+g_WYZ_State	// PLAY BIT 1 ON?
		bit 1,(HL)
		ret Z
		// TEMPO
		ld HL,+TempoCount	// CONTADOR TEMPO
		inc (HL)
		ld A,(g_WYZ_Tempo)
		cp (HL)
		jr NZ,PAUTAS
		ld (HL),0
		// INTERPRETA
		ld IY,+PSG_REG
		ld IX,+PointerA
		ld BC,+PSG_REG+PSG_REG_AMP_A
		call LOCALIZA_NOTA
		ld IY,+PSG_REG+PSG_REG_TONE_B
		ld IX,+PointerB
		ld BC,+PSG_REG+PSG_REG_AMP_B
		call LOCALIZA_NOTA
		ld IY,+PSG_REG+PSG_REG_TONE_C
		ld IX,+PointerC
		ld BC,+PSG_REG+PSG_REG_AMP_C
		call LOCALIZA_NOTA
		ld IX,+PointerP	// EL CANAL DE EFECTOS ENMASCARA OTRO CANAL
		call LOCALIZA_EFECTO
	PAUTAS:
		ld IY,+PSG_REG+PSG_REG_TONE_A
		ld IX,+PointerP_A
		ld HL,+PSG_REG+PSG_REG_AMP_A
		call PAUTA	// PAUTA CANAL A
		ld IY,+PSG_REG+PSG_REG_TONE_B
		ld IX,+PointerP_B
		ld HL,+PSG_REG+PSG_REG_AMP_B
		call PAUTA	// PAUTA CANAL B
		ld IY,+PSG_REG+PSG_REG_TONE_C
		ld IX,+PointerP_C
		ld HL,+PSG_REG+PSG_REG_AMP_C
		call PAUTA	// PAUTA CANAL C
		ret
		// DECODIFICA NOTAS DE UN CANAL
		// IN (DE)=DIRECCION DESTINO
		// NOTA=0 FIN CANAL
		// NOTA=1 SILENCIO
		// NOTA=2 PUNTILLO
		// NOTA=3 COMANDO I
	DECODE_CANAL:
		ld A,(HL)
		and A	// FIN DEL CANAL?
		jr Z,FIN_DEC_CANAL
		call GETLEN
		cp 0b00000001	// ES SILENCIO?
		jr NZ,NO_SILENCIO
		set 6,A
		jr NO_MODIFICA
	NO_SILENCIO:
		cp 0b00111110	// ES PUNTILLO?
		jr NZ,NO_PUNTILLO
		or A
		rrc B
		xor A
		jr NO_MODIFICA
	NO_PUNTILLO:
		cp 0b00111111	// ES COMANDO?
		jr NZ,NO_MODIFICA
		bit 0,B	// COMADO=INSTRUMENTO?
		jr Z,NO_INSTRUMENTO
		ld A,0b11000001	// CODIGO DE INSTRUMENTO
		ld (DE),A
		inc HL
		inc DE
		ld A,(HL)	// N� DE INSTRUMENTO
		ld (DE),A
		inc DE
		inc HL
		ld A,(HL)	// VOLUMEN RELATIVO DEL INSTRUMENTO
		ld (DE),A
		inc DE
		inc HL
		jr DECODE_CANAL
	NO_INSTRUMENTO:
		bit 2,B
		jr Z,NO_ENVOLVENTE
		ld A,0b11000100	// CODIGO ENVOLVENTE
		ld (DE),A
		inc DE
		inc HL
		ld A,(HL)
		ld (DE),A
		inc DE
		inc HL
		jr DECODE_CANAL
	NO_ENVOLVENTE:
		bit 1,B
		jr Z,NO_MODIFICA
		ld A,0b11000010	// CODIGO EFECTO
		ld (DE),A
		inc HL
		inc DE
		ld A,(HL)
		call GETLEN
	NO_MODIFICA:
		ld (DE),A
		inc DE
		xor A
		djnz NO_MODIFICA
		set 7,A
		set 0,A
		ld (DE),A
		inc DE
		inc HL
		ret	// ** JR      DECODE_CANAL
	FIN_DEC_CANAL:
		set 7,A
		ld (DE),A
		inc DE
		ret
	GETLEN:
		ld B,A
		and 0b00111111
		push AF
		ld A,B
		and 0b11000000
		rlca
		rlca
		inc A
		ld B,A
		ld A,0b10000000
	DCBC0:
		rlca
		djnz DCBC0
		ld B,A
		pop AF
		ret
		// LOCALIZA NOTA CANAL A
		// IN [PointerA]
		// LOCALIZA NOTA CANAL A
		// IN [PointerA]
	LOCALIZA_NOTA:
		ld L,(IX+PointerA - PointerA)	// HL=[PointerA_C_B]
		ld H,(IX+PointerA - PointerA+1)
		ld A,(HL)
		and 0b11000000	// COMANDO?
		cp 0b11000000
		jr NZ,LNJP0
		// BIT[0]=INSTRUMENTO
	COMANDOS:
		ld A,(HL)
		bit 0,A	// INSTRUMENTO
		jr Z,COM_EFECTO
		inc HL
		ld A,(HL)	// N° DE PAUTA
		inc HL
		ld E,(HL)
		push HL	// TEMPO
		ld HL,+g_WYZ_Tempo
		bit 5,E
		jr Z,NO_DEC_TEMPO
		dec (HL)
	NO_DEC_TEMPO:
		bit 6,E
		jr Z,NO_INC_TEMPO
		inc (HL)
	NO_INC_TEMPO:
		res 5,E	// SIEMPRE RESETEA LOS BITS DE TEMPO
		res 6,E
		pop HL
		ld (IX+VOL_INST_A - PointerA),E	// REGISTRO DEL VOLUMEN RELATIVO
		inc HL
		ld (IX+PointerA - PointerA),L
		ld (IX+PointerA - PointerA+1),H
		ld HL,(INST_TABLE)	// (v sdcc) HL,#_INST_TABLE
		call EXT_WORD
		ld (IX+PointerP_A0 - PointerA),L
		ld (IX+PointerP_A0 - PointerA+1),H
		ld (IX+PointerP_A - PointerA),L
		ld (IX+PointerP_A - PointerA+1),H
		ld L,C
		ld H,B
		res 4,(HL)	// APAGA EFECTO ENVOLVENTE
		xor A
		ld (AYREGS+PSG_REG_SHAPE),A
		ld (PSG_REG+PSG_REG_SHAPE),A
		// LD     [ENVOLVENTE_BACK],A   //08.13 RESETEA EL BACKUP DE LA ENVOLVENTE
		jr LOCALIZA_NOTA
	COM_EFECTO:
		bit 1,A	// EFECTO DE SONIDO
		jr Z,COM_ENVOLVENTE
		inc HL
		ld A,(HL)
		inc HL
		ld (IX+PointerA - PointerA),L
		ld (IX+PointerA - PointerA+1),H
		call WYZ_PlayFX
		ret
	COM_ENVOLVENTE:
		bit 2,A
		ret Z	// IGNORA - ERROR
		inc HL
		ld A,(HL)	// CARGA CODIGO DE ENVOLVENTE
		ld (ENVOLVENTE),A
		inc HL
		ld (IX+PointerA - PointerA),L
		ld (IX+PointerA - PointerA+1),H
		ld L,C
		ld H,B
		ld (HL),0b00010000	// ENCIENDE EFECTO ENVOLVENTE
		jr LOCALIZA_NOTA
	LNJP0:
		ld A,(HL)
		inc HL
		bit 7,A
		jr Z,NO_FIN_CANAL_A
		bit 0,A
		jr Z,FIN_CANAL_A
	FIN_NOTA_A:
		ld E,(IX+CANAL_A - PointerA)
		ld D,(IX+CANAL_A - PointerA+1)	// PUNTERO BUFFER AL INICIO
		ld (IX+PointerA - PointerA),E
		ld (IX+PointerA - PointerA+1),D
		ld L,(IX+PointerDECA - PointerA)	// CARGA PUNTERO DECODER
		ld H,(IX+PointerDECA - PointerA+1)
		push BC
		call DECODE_CANAL	// DECODIFICA CANAL
		pop BC
		ld (IX+PointerDECA - PointerA),L	// GUARDA PUNTERO DECODER
		ld (IX+PointerDECA - PointerA+1),H
		jp LOCALIZA_NOTA
	FIN_CANAL_A:
		ld HL,+g_WYZ_State	// LOOP?
		bit 4,(HL)
		jr NZ,FCA_CONT
		pop AF
		set 7,(HL)	// End song
		jp WYZ_Pause
	FCA_CONT:
		ld L,(IX+PointerL_DECA - PointerA)	// CARGA PUNTERO INICIAL DECODER
		ld H,(IX+PointerL_DECA - PointerA+1)
		ld (IX+PointerDECA - PointerA),L
		ld (IX+PointerDECA - PointerA+1),H
		jr FIN_NOTA_A
	NO_FIN_CANAL_A:
		ld (IX+PointerA - PointerA),L	// [PointerA_B_C]=HL GUARDA PUNTERO
		ld (IX+PointerA - PointerA+1),H
		and A	// NO REPRODUCE NOTA SI NOTA=0
		jr Z,FIN_RUTINA
		bit 6,A	// SILENCIO?
		jr Z,NO_SILENCIO_A
		ld A,(BC)
		and 0b00010000
		jr NZ,SILENCIO_ENVOLVENTE
		xor A
		ld (BC),A	// RESET VOLUMEN DEL CORRESPODIENTE CHIP
		ld (IY+0),A
		ld (IY+1),A
		ret
	SILENCIO_ENVOLVENTE:
		ld A,0xFF
		ld (PSG_REG+PSG_REG_ENV),A
		ld (PSG_REG+PSG_REG_ENV+1),A
		xor A
		ld (PSG_REG+PSG_REG_SHAPE),A
		ld (IY+0),A
		ld (IY+1),A
		ret
	NO_SILENCIO_A:
		ld (IX+REG_NOTA_A - PointerA),A	// REGISTRO DE LA NOTA DEL CANAL
		call NOTA	// REPRODUCE NOTA
		ld L,(IX+PointerP_A0 - PointerA)	// HL=[PointerP_A0] RESETEA PAUTA
		ld H,(IX+PointerP_A0 - PointerA+1)
		ld (IX+PointerP_A - PointerA),L	// [PointerP_A]=HL
		ld (IX+PointerP_A - PointerA+1),H
	FIN_RUTINA:
		ret
		// LOCALIZA EFECTO
		// IN HL=[PointerP]
	LOCALIZA_EFECTO:
		ld L,(IX+0)	// HL=[PointerP]
		ld H,(IX+1)
		ld A,(HL)
		cp 0b11000010
		jr NZ,LEJP0
		inc HL
		ld A,(HL)
		inc HL
		ld (IX+0),L
		ld (IX+1),H
		call WYZ_PlayFX
		ret
	LEJP0:
		inc HL
		bit 7,A
		jr Z,NO_FIN_CANAL_P
		bit 0,A
		jr Z,FIN_CANAL_P
	FIN_NOTA_P:
		ld DE,(CANAL_P)
		ld (IX+0),E
		ld (IX+1),D
		ld HL,(PointerDECP)	// CARGA PUNTERO DECODER
		push BC
		call DECODE_CANAL	// DECODIFICA CANAL
		pop BC
		ld (PointerDECP),HL	// GUARDA PUNTERO DECODER
		jp LOCALIZA_EFECTO
	FIN_CANAL_P:
		ld HL,(PointerL_DECP)	// CARGA PUNTERO INICIAL DECODER
		ld (PointerDECP),HL
		jr FIN_NOTA_P
	NO_FIN_CANAL_P:
		ld (IX+0),L	// [PointerA_B_C]=HL GUARDA PUNTERO
		ld (IX+1),H
		ret
		// PAUTA DE LOS 3 CANALES
		// IN:[IX]:PUNTERO DE LA PAUTA
		// (HL):REGISTRO DE VOLUMEN
		// [IY]:REGISTROS DE FRECUENCIA
		// FORMATO PAUTA
		// 7    6     5     4   3-0    3-0
		// BYTE 1 [LOOP|OCT-1|OCT+1|ORNMT|VOL] - BYTE 2 [ | | | |PITCH/NOTA]
	PAUTA:
		bit 4,(HL)	// SI LA ENVOLVENTE ESTA ACTIVADA NO ACTUA PAUTA
		ret NZ
		ld A,(IY+0)
		ld B,(IY+1)
		or B
		ret Z
		push HL
	PCAJP4:
		ld L,(IX+0)
		ld H,(IX+1)
		ld A,(HL)
		bit 7,A	// LOOP / EL RESTO DE BITS NO AFECTAN
		jr Z,PCAJP0
		and 0b00011111	// M�XIMO LOOP PAUTA [0,32]X2!!!-> PARA ORNAMENTOS
		rlca	// X2
		ld D,0
		ld E,A
		sbc HL,DE
		ld A,(HL)
	PCAJP0:
		bit 6,A	// OCTAVA -1
		jr Z,PCAJP1
		ld E,(IY+0)
		ld D,(IY+1)
		and A
		rrc D
		rr E
		ld (IY+0),E
		ld (IY+1),D
		jr PCAJP2
	PCAJP1:
		bit 5,A	// OCTAVA +1
		jr Z,PCAJP2
		ld E,(IY+0)
		ld D,(IY+1)
		and A
		rlc E
		rl D
		ld (IY+0),E
		ld (IY+1),D
	PCAJP2:
		ld A,(HL)
		bit 4,A
		jr NZ,PCAJP6	// ORNAMENTOS SELECCIONADOS
		// FUNCION PITCH DE FRECUENCIA
		inc HL
		push HL
		ld E,A
		ld A,(HL)	// PITCH DE FRECUENCIA
		ld L,A
		and A
		ld A,E
		jr Z,ORNMJP1
		ld A,(IY+0)	// SI LA FRECUENCIA ES 0 NO HAY PITCH
		add A,(IY+1)
		and A
		ld A,E
		jr Z,ORNMJP1
		bit 7,L
		jr Z,ORNNEG
		ld H,0xFF
		jr PCAJP3
	ORNNEG:
		ld H,0
	PCAJP3:
		ld E,(IY+0)
		ld D,(IY+1)
		adc HL,DE
		ld (IY+0),L
		ld (IY+1),H
		jr ORNMJP1
		// FUNCION ORNAMENTOS
	PCAJP6:
		inc HL
		push HL
		push AF
		ld A,(IX+REG_NOTA_A - PointerP_A)	// RECUPERA REGISTRO DE NOTA EN EL CANAL
		ld E,(HL)
		adc E	// +- NOTA
		call TABLA_NOTAS
		pop AF
	ORNMJP1:
		pop HL
		inc HL
		ld (IX+0),L
		ld (IX+1),H
	PCAJP5:
		pop HL
		ld B,(IX+VOL_INST_A - PointerP_A)	// VOLUMEN RELATIVO
		add B
		jp P,PCAJP7
		ld A,1	// NO SE EXTIGUE EL VOLUMEN
	PCAJP7:
		and 0b00001111	// VOLUMEN FINAL MODULADO
		ld (HL),A
		ret
		// NOTA : REPRODUCE UNA NOTA
		// IN [A]=CODIGO DE LA NOTA
		// [IY]=REGISTROS DE FRECUENCIA
	NOTA:
		ld L,C
		ld H,B
		bit 4,(HL)
		ld B,A
		jr NZ,EVOLVENTES
		ld A,B
	TABLA_NOTAS:
		ld HL,(NOTE_TABLE)	// BUSCA FRECUENCIA
		call EXT_WORD
		ld (IY+0),L
		ld (IY+1),H
		ret
		// IN [A]=CODIGO DE LA ENVOLVENTE
		// [IY]=REGISTRO DE FRECUENCIA
	EVOLVENTES:
		ld HL,(NOTE_TABLE)
		// SUB	12
		rlca	// X2
		ld D,0
		ld E,A
		add HL,DE
		ld E,(HL)
		inc HL
		ld D,(HL)
		push DE
		ld A,(ENVOLVENTE)	// FRECUENCIA DEL CANAL ON/OFF
		rra
		jr NC,FRECUENCIA_OFF
		ld (IY+0),E
		ld (IY+1),D
		jr CONT_ENV
	FRECUENCIA_OFF:
		ld DE,0
		ld (IY+0),E
		ld (IY+1),D
		// CALCULO DEL RATIO (OCTAVA ARRIBA)
	CONT_ENV:
		pop DE
		push AF
		push BC
		and 0b00000011
		ld B,A
		// INC	B
		// AND	A			//1/2
		rr D
		rr E
	CRTBC0:
		// AND   A   //1/4 - 1/8 - 1/16
		rr D
		rr E
		djnz CRTBC0
		ld A,E
		ld (PSG_REG+PSG_REG_ENV),A
		ld A,D
		and 0b00000011
		ld (PSG_REG+PSG_REG_ENV+1),A
		pop BC
		pop AF	// SELECCION FORMA DE ENVOLVENTE
		rra
		and 0b00000110	// $08,$0A,$0C,$0E
		add 8
		ld (PSG_REG+PSG_REG_SHAPE),A
		ld (ENVOLVENTE_BACK),A
		ret
		// EXTRAE UN WORD DE UNA TABLA
		// IN:(HL)=DIRECCION TABLA
		// [A]= POSICION
		// OUT(HL)=WORD
	EXT_WORD:
		ld D,0
		rlca
		ld E,A
		add HL,DE
		ld E,(HL)
		inc HL
		ld D,(HL)
		ex DE,HL
		ret
	__endasm;
}
