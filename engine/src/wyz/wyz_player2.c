// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │  ▄▄ ▄ ▄▄ ▄ ▄▄▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██ █ ▀█▄▀  ▄█▀
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▀█▀█  ██  ██▄▄
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// WYZ player module
// 
// From MSX PSG proPLAYER V0.3 - WYZ 47d
//─────────────────────────────────────────────────────────────────────────────

//-----------------------------------------------------------------------------
// INCLUDES
//-----------------------------------------------------------------------------
#include "wyz_player2.h"
#include "asm.h"

//-----------------------------------------------------------------------------
// DEFINES
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// VARIABLES
//-----------------------------------------------------------------------------

u16 g_WYZ_SongTable;
u16 g_WYZ_InstrumentTable;
u16 g_WYZ_SoundTable;
u16 g_WYZ_NoteTable;

u8  CANAL_A_BUFFER[WYZ_CHAN_BUFFER_SIZE];
u8  CANAL_B_BUFFER[WYZ_CHAN_BUFFER_SIZE];
u8  CANAL_C_BUFFER[WYZ_CHAN_BUFFER_SIZE];
#if (WYZ_CHANNELS == WYZ_6CH)
u8  CANAL_D_BUFFER[WYZ_CHAN_BUFFER_SIZE];
u8  CANAL_E_BUFFER[WYZ_CHAN_BUFFER_SIZE];
u8  CANAL_F_BUFFER[WYZ_CHAN_BUFFER_SIZE];
#endif
u8  CANAL_P_BUFFER[WYZ_CHAN_BUFFER_SIZE];

u8  HYBRID;				// Hybrid tempo
						//  BIT 6 = Alternator
						//  BIT 7 = Hybrid ON/OFF

u8  g_WYZ_State;		// Switches 1=ON 0=OFF
// 7 6 5 4 3 2 1 0
//       │ │ │ │ └── Load song ON/OFF
//       │ │ │ └──── Player ON/OFF
//       │ │ └────── Effects ON/OFF
//       │ └──────── SFX ON/OFF
//       └────────── Loop
#define INTERR		g_WYZ_State

u8  g_WYZ_Music;		// Music no.
#define SONG		g_WYZ_Music
u8  g_WYZ_Tempo;		// Tempo
#define TEMPO		g_WYZ_Tempo
u8  TTEMPO;				// Tempo counter
u8  g_WYZ_Header;		// Music data header
#define HEADER		g_WYZ_Header

u16 POINTER_A;			// Channel pointer A
u16 POINTER_B;			// Channel pointer B
u16 POINTER_C;			// Channel pointer C
#if (WYZ_CHANNELS == WYZ_6CH)
u16 POINTER_D;			// Channel pointer D
u16 POINTER_E;			// Channel pointer E
u16 POINTER_F;			// Channel pointer F
#endif

u16 CANAL_A;			// Music start address A
u16 CANAL_B;			// Music start address B
u16 CANAL_C;			// Music start address C
#if (WYZ_CHANNELS == WYZ_6CH)
u16 CANAL_D;			// Music start address D
u16 CANAL_E;			// Music start address E
u16 CANAL_F;			// Music start address F
#endif

u16 POINTER_P_A;		// PUNTERO PAUTA CANAL A
u16 POINTER_P_B;		// PUNTERO PAUTA CANAL B
u16 POINTER_P_C;		// PUNTERO PAUTA CANAL C
#if (WYZ_CHANNELS == WYZ_6CH)
u16 POINTER_P_D;		// PUNTERO PAUTA CANAL D
u16 POINTER_P_E;		// PUNTERO PAUTA CANAL E
u16 POINTER_P_F;		// PUNTERO PAUTA CANAL F
#endif

u16 POINTER_P_A0;		// INI PUNTERO PAUTA CANAL A
u16 POINTER_P_B0;		// INI PUNTERO PAUTA CANAL B
u16 POINTER_P_C0;		// INI PUNTERO PAUTA CANAL C
#if (WYZ_CHANNELS == WYZ_6CH)
u16 POINTER_P_D0;		// INI PUNTERO PAUTA CANAL D
u16 POINTER_P_E0;		// INI PUNTERO PAUTA CANAL E
u16 POINTER_P_F0;		// INI PUNTERO PAUTA CANAL F
#endif

u16 POINTER_P_DECA;		// PUNTERO DE INICIO DEL DECODER CANAL A
u16 POINTER_P_DECB;		// PUNTERO DE INICIO DEL DECODER CANAL B
u16 POINTER_P_DECC;		// PUNTERO DE INICIO DEL DECODER CANAL C
#if (WYZ_CHANNELS == WYZ_6CH)
u16 POINTER_P_DECD;		// PUNTERO DE INICIO DEL DECODER CANAL D
u16 POINTER_P_DECE;		// PUNTERO DE INICIO DEL DECODER CANAL E
u16 POINTER_P_DECF;		// PUNTERO DE INICIO DEL DECODER CANAL F
#endif

u16 POINTER_DECA;		// PUNTERO DECODER CANAL A
u16 POINTER_DECB;		// PUNTERO DECODER CANAL B
u16 POINTER_DECC;		// PUNTERO DECODER CANAL C       
#if (WYZ_CHANNELS == WYZ_6CH)
u16 POINTER_DECD;		// PUNTERO DECODER CANAL D
u16 POINTER_DECE;		// PUNTERO DECODER CANAL E
u16 POINTER_DECF;		// PUNTERO DECODER CANAL F       
#endif

u8  REG_NOTA_A;			// Registration of the note in the channel A
u8  VOL_INST_A;			// Relative instrument volume of channel A
u8  REG_NOTA_B;			// Registration of the note in the channel B
u8  VOL_INST_B;			// Relative instrument volume of channel B					;VACIO
u8  REG_NOTA_C;			// Registration of the note in the channel C
u8  VOL_INST_C;			// Relative instrument volume of channel C
#if (WYZ_CHANNELS == WYZ_6CH)
u8  REG_NOTA_D;			// Registration of the note in the channel D
u8  VOL_INST_D;			// Relative instrument volume of channel D
u8  REG_NOTA_E;			// Registration of the note in the channel E
u8  VOL_INST_E;			// Relative instrument volume of channel E					;VACIO
u8  REG_NOTA_F;			// Registration of the note in the channel F
u8  VOL_INST_F;			// Relative instrument volume of channel F
#endif

u16 POINTER_L_DECA;		// Decoder loop start pointer channel A
u16 POINTER_L_DECB;		// Decoder loop start pointer channel B
u16 POINTER_L_DECC;		// Decoder loop start pointer channel C
#if (WYZ_CHANNELS == WYZ_6CH)
u16 POINTER_L_DECD;		// Decoder loop start pointer channel D
u16 POINTER_L_DECE;		// Decoder loop start pointer channel E
u16 POINTER_L_DECF;		// Decoder loop start pointer channel F
#endif

// Rhythm effects channel - Masks other channel
u16 POINTER_P;			// Effects channel pointer
u16 CANAL_P;			// Effects start address
u16 POINTER_P_DECP;		// Channel P decoder start pointer
u16 POINTER_DECP;		// Channel P decoder pointer
u16 POINTER_L_DECP;		// Decoder loop start pointer channel P
// u8  SELECT_CANAL_P;		// Rhythm effect channel selection

u16 SFX_L;				// Address buffer effects rhythm effects low register
u16 SFX_H;				// Address buffering rate effects high register
u16 SFX_V;				// Address buffer effects rhythm effects volume register
u16 SFX_MIX;			// Address buffer effects rhythm effects register mixer

// Sound effects
u8  N_SONIDO;			// Sound number
u16 POINTER_SONIDO;		// Pointer of the sound being played

// PSG register buffers
#if (WYZ_USE_DIRECT_ACCESS)
	u8 PSG_REG_INT[14];
	u8 PSG_REG_BAK[14];
	#if (WYZ_CHANNELS == WYZ_6CH)
	u8 PSG_REG_EXT[14];
	#endif
#else
	#define PSG_REG_INT g_PSG_Regs
	u8 PSG_REG_BAK[14];
	#define PSG_REG_EXT g_PSG2_Regs
#endif

// Envelope
u8 ENVOLVENTE;			// Shape of the envelope
// 7 6 5 4 3 2 1 0
//         │ │ │ └── Frequency channel ON/OFF
//         │ └─┴──── Ratio 
//         └──────── Form
u8 ENVOLVENTE_BACK;		// Backup of the envelope shape



//-----------------------------------------------------------------------------
// FUNCTIONS
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
void WYZ_InitPlayer()
{
	WYZ_Stop();
	
	__asm
		// -- Music initial data
		ld HL,+CANAL_A_BUFFER	// Reserve memory for sound buffering (main PSG)
		ld (CANAL_A),HL	// Recommended 16 or more bytes per channel.
		ld HL,+CANAL_B_BUFFER
		ld (CANAL_B),HL
		ld HL,+CANAL_C_BUFFER
		ld (CANAL_C),HL
#if (WYZ_CHANNELS == WYZ_6CH)
		ld HL,+CANAL_D_BUFFER	// Reserve memory for sound buffering (secondary PSG)
		ld (CANAL_D),HL	// Recommended 16 or more bytes per channel.
		ld HL,+CANAL_E_BUFFER
		ld (CANAL_E),HL
		ld HL,+CANAL_F_BUFFER
		ld (CANAL_F),HL
#endif
		ld HL,+CANAL_P_BUFFER
		ld (CANAL_P),HL
	__endasm;
}

//-----------------------------------------------------------------------------
//
__NAKED void WYZ_Decode()
{
	__asm
		push ix	// Backup C frame buffer
	INICIO:
#if (WYZ_USE_DIRECT_ACCESS)
		call ROUT_INT
#if (WYZ_CHANNELS == WYZ_6CH)
		call ROUT_EXT
#endif // (WYZ_CHANNELS == WYZ_6CH)
#endif // (WYZ_USE_DIRECT_ACCESS)
		ld HL,+PSG_REG_INT
		ld DE,+PSG_REG_BAK
		ld BC,14
		ldir
		call REPRODUCE_SONIDO
		call PLAY
		// CALL	REPRODUCE_EFECTO
		pop ix	// Restore C frame buffer
		ret
		// Plays internal PSG sound effects
	REPRODUCE_SONIDO:
		ld HL,+INTERR
		bit 2,(HL)	// Is effect == ON?
		ret Z
		ld HL,(POINTER_SONIDO)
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
		bit 7,A	// The most significant bit activate enveloppe
		jr Z,NO_ENVOLVENTES_SONIDO
		ld A,0x12
		ld (DE),A
		inc HL
		ld A,(HL)
		ld (PSG_REG_BAK+11),A
		inc HL
		ld A,(HL)
		ld (PSG_REG_BAK+12),A
		inc HL
		ld A,(HL)
		cp 1
		jr Z,NO_ENVOLVENTES_SONIDO	// Does not write the envelope if its value is 1
		ld (PSG_REG_BAK+13),A
	NO_ENVOLVENTES_SONIDO:
		ld A,B
		res 7,A
		and A
		jr Z,NO_RUIDO
		ld (PSG_REG_BAK+6),A
		ld A,(SFX_MIX)
		jr SI_RUIDO
	NO_RUIDO:
		xor A
		ld (PSG_REG_BAK+6),A
		ld A,0b10111000
	SI_RUIDO:
		ld (PSG_REG_BAK+7),A
		inc HL
		ld (POINTER_SONIDO),HL
		ret
	FIN_SONIDO:
		ld HL,+INTERR
		res 2,(HL)	// Effect = OFF
		ld A,(ENVOLVENTE_BACK)	// Does not restore the envelope if it is 0
		and A
		jr Z,FIN_NOPLAYER
		// xor	a //  ***
#if (WYZ_CHANNELS == WYZ_6CH)
		ld (PSG_REG_INT+13),A	// Restores the envelope after the sfx
#else
		ld (PSG_REG_BAK+13),A	// Restores the envelope after the sfx
#endif
	FIN_NOPLAYER:
		ld A,0b10111000
		ld (PSG_REG_BAK+7),A
		ret
		// Dumps sound buffer to psg
	ROUT_INT:
		ld A,(PSG_REG_INT+13)
		and A	// Is zero?
		jr Z,NO_BACKUP_ENVOLVENTE
		ld (ENVOLVENTE_BACK),A	// Saves the envelope in the backup
	NO_BACKUP_ENVOLVENTE:
		xor A
		ld C,+P_PSG_REGS
		ld HL,+PSG_REG_BAK
	LOUT_INT:
		out (C),A
		inc C
		outi
		dec C
		inc A
		cp 13
		jr NZ,LOUT_INT
		out (C),A
		ld A,(HL)
		and A
		ret Z
		inc C
		out (C),A
		xor A
		ld (PSG_REG_BAK+13),A
		ld (PSG_REG_INT+13),A
		ret
#if (WYZ_CHANNELS == WYZ_6CH)
	ROUT_EXT:
		xor A
		ld C,+P_PSG_EXT_REGS
		ld HL,+PSG_REG_EXT
	LOUT_EXT:
		out (C),A
		inc C
		outi
		dec C
		inc A
		cp 13
		jr NZ,LOUT_EXT
		out (C),A
		ld A,(HL)
		and A
		ret Z
		inc C
		out (C),A
		xor A
		// LD		(_PSG_REG_EXT+13),A
		// LD		(_PSG_REG_INT+13),A
		ret
#endif
		// Starts sound no. (A)
	INICIA_SONIDO:
#if (WYZ_CHANNELS == WYZ_6CH)
		// CP		#8						// SFX speech
		// JP		Z,SLOOP
#else
		// CP		#19						// SFX speech
		// JP		NC,SET_SAMPLE_P
#endif
		ld HL,(g_WYZ_SoundTable)
		call EXT_WORD
		ld (POINTER_SONIDO),HL
		ld HL,+INTERR
		set 2,(HL)	// Effect = ON
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Stop music playback
void WYZ_Stop()
{
	__asm
	PLAYER_OFF:
		xor A	// Important if there is no music
		ld (INTERR),A	// Reset all state flags
		// LD		(FADE),A				// Only if there is fade out
	CLEAR_PSG_BUFFER:
		ld HL,+PSG_REG_INT
		ld DE,+PSG_REG_INT+1
		ld BC,13
		ld (HL),A
		ldir
		ld A,0b10111000	// Set PSG mixer register (just in case)
		ld (PSG_REG_INT+7),A
		ld HL,+PSG_REG_INT
		ld DE,+PSG_REG_BAK
		ld BC,14
		ldir
#if (WYZ_CHANNELS == WYZ_6CH)
		ld HL,+PSG_REG_INT
		ld DE,+PSG_REG_EXT
		ld BC,14
		ldir
#endif
#if (WYZ_USE_DIRECT_ACCESS)
		call ROUT_INT
#if (WYZ_CHANNELS == WYZ_6CH)
		call ROUT_EXT
#endif // (WYZ_CHANNELS == WYZ_6CH)
#endif // (WYZ_USE_DIRECT_ACCESS)
	__endasm;

#if (!WYZ_USE_DIRECT_ACCESS)
	PSG_Apply();
#endif
}

//-----------------------------------------------------------------------------
// Load a song
// IN:(A)=Song no.
__NAKED void WYZ_Play(u8 music)
{
	// music: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// music
	CARGA_CANCION:
		ld HL,+INTERR	// Load song
		set 1,(HL)	// Playing = ON
		ld HL,+SONG
		ld (HL),A	// No. A
		// Decodify
		// IN-> INTERR 0 ON
		// SONG
		// Load song YES/NO
	DECODE_SONG:
		// ---- Read song header
		// -- Header byte [0]
		// 7 6 5 4 3 2 1 0
		// │ └─┴─┴─┴─┴─┴─┴── Tempo (7-bits)
		// └──────────────── Hybrid tempo ON/OFF
		ld A,(SONG)
		ld HL,(g_WYZ_SongTable)
		call EXT_WORD
		ld A,(HL)
		and 0b01111111
		ld (TEMPO),A
		dec A
		ld (TTEMPO),A
		ld A,(HL)
		and 0b10000000
		ld (HYBRID),A
		// -- Header byte [1]
		// 7 6 5 4 3 2 1 0
		// │     │ │ │ └── Loop ON/OFF
		// │     │ │ └──── FX on channel A
		// │     │ └────── FX on channel B
		// │     └──────── FX on channel C
		// └────────────── Frequency (0:50 Hz, 1:60 Hz)
		inc HL	// LOOP 1=ON/0=OFF?
		ld A,(HL)
		ld (HEADER),A
		bit 0,A
		jr Z,NPTJP0
		push HL
		ld HL,+INTERR
		set 4,(HL)	// Loop = ON
		pop HL
		// Selection of the rhythm effect channel
	NPTJP0:
		and 0b00000110
		rra
		// LD		(SELECT_CANAL_P),A
		push HL
		ld HL,+TABLA_DATOS_CANAL_SFX
		call EXT_WORD
		push HL
		pop IY
		ld E,(IY+0)
		ld D,(IY+1)
		ld (SFX_L),DE
		ld E,(IY+2)
		ld D,(IY+3)
		ld (SFX_H),DE
		ld E,(IY+4)
		ld D,(IY+5)
		ld (SFX_V),DE
		ld A,(IY+6)
		ld (SFX_MIX),A
		pop HL
		inc HL	// 2 bytes reserved
		inc HL
		inc HL
		// Search and save start of channels in the mus module (optimize)
		// Add loop offset
		push HL	// IY start offset loop per channel
		pop IY
#if (WYZ_CHANNELS == WYZ_6CH)
		ld DE,0x0008+6	// To start of channel A (for 6 channels)
#else
		ld DE,0x0008	// To start of channel A
#endif
		add HL,DE
		ld (POINTER_P_DECA),HL	// Guard pointer home internal channels
		ld E,(IY+0)
		ld D,(IY+1)
		add HL,DE
		ld (POINTER_L_DECA),HL	// Saves pointer start loop
		call BGICMODBC1
		ld (POINTER_P_DECB),HL
		ld E,(IY+2)
		ld D,(IY+3)
		add HL,DE
		ld (POINTER_L_DECB),HL
		call BGICMODBC1
		ld (POINTER_P_DECC),HL
		ld E,(IY+4)
		ld D,(IY+5)
		add HL,DE
		ld (POINTER_L_DECC),HL
#if (WYZ_CHANNELS == WYZ_6CH)
		call BGICMODBC1
		ld (POINTER_P_DECD),HL	// Guard pointer home external channels
		ld E,(IY+6)
		ld D,(IY+7)
		add HL,DE
		ld (POINTER_L_DECD),HL	// Saves pointer start loop
		call BGICMODBC1
		ld (POINTER_P_DECE),HL
		ld E,(IY+8)
		ld D,(IY+9)
		add HL,DE
		ld (POINTER_L_DECE),HL
		call BGICMODBC1
		ld (POINTER_P_DECF),HL
		ld E,(IY+10)
		ld D,(IY+11)
		add HL,DE
		ld (POINTER_L_DECF),HL
		call BGICMODBC1
		ld (POINTER_P_DECP),HL
		ld E,(IY+12)
		ld D,(IY+13)
		add HL,DE
		ld (POINTER_L_DECP),HL
#else
		call BGICMODBC1
		ld (POINTER_P_DECP),HL
		ld E,(IY+6)
		ld D,(IY+7)
		add HL,DE
		ld (POINTER_L_DECP),HL
#endif
		// Read data from the notes
		// 7 6 5 4 3 2 1 0
		// │ │ └─┴─┴─┴─┴─┴── Note
		// └─┴────────────── Length
	INIT_DECODER:
		ld DE,(CANAL_A)
		ld (POINTER_A),DE
		ld HL,(POINTER_P_DECA)
		call DECODE_CANAL	// Canal A
		ld (POINTER_DECA),HL
		ld DE,(CANAL_B)
		ld (POINTER_B),DE
		ld HL,(POINTER_P_DECB)
		call DECODE_CANAL	// Canal B
		ld (POINTER_DECB),HL
		ld DE,(CANAL_C)
		ld (POINTER_C),DE
		ld HL,(POINTER_P_DECC)
		call DECODE_CANAL	// Canal C
		ld (POINTER_DECC),HL
#if (WYZ_CHANNELS == WYZ_6CH)
		ld DE,(CANAL_D)
		ld (POINTER_D),DE
		ld HL,(POINTER_P_DECD)
		call DECODE_CANAL	// Canal D
		ld (POINTER_DECD),HL
		ld DE,(CANAL_E)
		ld (POINTER_E),DE
		ld HL,(POINTER_P_DECE)
		call DECODE_CANAL	// Canal E
		ld (POINTER_DECE),HL
		ld DE,(CANAL_F)
		ld (POINTER_F),DE
		ld HL,(POINTER_P_DECF)
		call DECODE_CANAL	// Canal F
		ld (POINTER_DECF),HL
#endif
		ld DE,(CANAL_P)
		ld (POINTER_P),DE
		ld HL,(POINTER_P_DECP)
		call DECODE_CANAL	// Canal P
		ld (POINTER_DECP),HL
		ret
		// Search channel start
	BGICMODBC1:
		xor A	// Search byte 0
		ld E,0x3F	// Instrument code 0
		ld B,0xFF	// Module must have a length less than 0xFF00 ... o_O!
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
		// Decodes notes from channel 1
		// IN (DE)=Destination address
		// NOTA: 0 Channel end
		// NOTA: 1 Silence
		// NOTA: 2 Puntillo
		// NOTA: 3 Command I
	DECODE_CANAL:
		ld A,(HL)
		and A	// End of channel?
		jr Z,FIN_DEC_CANAL
		call GETLEN
		cp 0b00000001	// Is silence?
		jr NZ,NO_SILENCIO
		set 6,A
		jr NO_MODIFICA
	NO_SILENCIO:
		cp 0b00111110	// Is puntillo?
		jr NZ,NO_PUNTILLO
		or A
		rrc B
		xor A
		jr NO_MODIFICA
	NO_PUNTILLO:
		cp 0b00111111	// Is command?
		jr NZ,NO_MODIFICA
		bit 0,B	// Command=Instrument?
		jr Z,NO_INSTRUMENTO
		ld A,0b11000001	// Instrument code
		ld (DE),A
		inc HL
		inc DE
		ld A,(HL)	// Instrument no.
		ld (DE),A
		inc DE
		inc HL
		ld A,(HL)	// Relative size of the instrument
		ld (DE),A
		inc DE
		inc HL
		jr DECODE_CANAL
	NO_INSTRUMENTO:
		bit 2,B
		jr Z,NO_ENVOLVENTE
		ld A,0b11000100	// Envelope code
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
		ld A,0b11000010	// Effect code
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
		ret	// JR      DECODE_CANAL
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
		// PLAY __________________________________________________
	PLAY:
		ld HL,+INTERR	// Is playing == ON?
		bit 1,(HL)
		ret Z
		ld HL,+HYBRID
		bit 7,(HL)
		jr Z,TEMPO_ENTERO
		bit 6,(HL)
		jr Z,TEMPO_ENTERO
	TEMPO_SEMI:
		ld HL,+TTEMPO	// Tempo counter
		inc (HL)
		ld A,(TEMPO)
		dec A
		cp (HL)
		jr NZ,PAUTAS
		ld (HL),0
		ld HL,+HYBRID
		res 6,(HL)
		jr INTERPRETA
	TEMPO_ENTERO:
		ld HL,+TTEMPO	// Tempo counter
		inc (HL)
		ld A,(TEMPO)
		cp (HL)
		jr NZ,PAUTAS
		ld (HL),0
		ld HL,+HYBRID
		set 6,(HL)
	INTERPRETA:
		ld IY,+PSG_REG_INT	// Internal PSG
		ld IX,+POINTER_A
		ld BC,+PSG_REG_INT+8
		call LOCALIZA_NOTA
		ld IY,+PSG_REG_INT+2
		ld IX,+POINTER_B
		ld BC,+PSG_REG_INT+9
		call LOCALIZA_NOTA
		ld IY,+PSG_REG_INT+4
		ld IX,+POINTER_C
		ld BC,+PSG_REG_INT+10
		call LOCALIZA_NOTA
#if (WYZ_CHANNELS == WYZ_6CH)
		ld IY,+PSG_REG_EXT	// External PSG
		ld IX,+POINTER_D
		ld BC,+PSG_REG_EXT+8
		call LOCALIZA_NOTA
		ld IY,+PSG_REG_EXT+2
		ld IX,+POINTER_E
		ld BC,+PSG_REG_EXT+9
		call LOCALIZA_NOTA
		ld IY,+PSG_REG_EXT+4
		ld IX,+POINTER_F
		ld BC,+PSG_REG_EXT+10
		call LOCALIZA_NOTA
#endif
		ld IX,+POINTER_P	// The effect channel masks another channel
		call LOCALIZA_EFECTO
		// PAUTAS
	PAUTAS:
		ld IY,+PSG_REG_INT+0	// Internal PSG
		ld IX,+POINTER_P_A
		ld HL,+PSG_REG_INT+8
		call PAUTA	// Channel A pattern
		ld IY,+PSG_REG_INT+2
		ld IX,+POINTER_P_B
		ld HL,+PSG_REG_INT+9
		call PAUTA	// Channel B pattern
		ld IY,+PSG_REG_INT+4
		ld IX,+POINTER_P_C
		ld HL,+PSG_REG_INT+10
		call PAUTA	// Channel C pattern
#if (WYZ_CHANNELS == WYZ_6CH)
		ld IY,+PSG_REG_EXT+0	// External PSG
		ld IX,+POINTER_P_D
		ld HL,+PSG_REG_EXT+8
		call PAUTA	// Channel D pattern
		ld IY,+PSG_REG_EXT+2
		ld IX,+POINTER_P_E
		ld HL,+PSG_REG_EXT+9
		call PAUTA	// Channel E pattern
		ld IY,+PSG_REG_EXT+4
		ld IX,+POINTER_P_F
		ld HL,+PSG_REG_EXT+10
		call PAUTA	// Channel F pattern
#endif
		ret
		// Locates channel note A
		// IN (POINTER_A)
	LOCALIZA_NOTA:
		ld L,(IX+POINTER_A-POINTER_A+0)	// HL=(POINTER_A_C_B)
		ld H,(IX+POINTER_A-POINTER_A+1)
		ld A,(HL)
		and 0b11000000	// Command?
		cp 0b11000000
		jr NZ,LNJP0
		// BIT(0)=Instrument
	COMANDOS:
		ld A,(HL)
		bit 0,A	// Instrument
		jr Z,COM_EFECTO
		inc HL
		ld A,(HL)	// Pattern no.
		inc HL
		ld E,(HL)
		push HL	// Tempo
		ld HL,+TEMPO
		bit 5,E
		jr Z,NO_DEC_TEMPO
		dec (HL)
	NO_DEC_TEMPO:
		bit 6,E
		jr Z,NO_INC_TEMPO
		inc (HL)
	NO_INC_TEMPO:
		res 5,E	// Always reset the tempo bits
		res 6,E
		pop HL
		ld (IX+VOL_INST_A-POINTER_A),E	// Relative volume register
		inc HL
		ld (IX+POINTER_A-POINTER_A+0),L
		ld (IX+POINTER_A-POINTER_A+1),H
		ld HL,(g_WYZ_InstrumentTable)
		call EXT_WORD
		ld (IX+POINTER_P_A0-POINTER_A+0),L
		ld (IX+POINTER_P_A0-POINTER_A+1),H
		ld (IX+POINTER_P_A-POINTER_A+0),L
		ld (IX+POINTER_P_A-POINTER_A+1),H
		ld L,C
		ld H,B
		res 4,(HL)	// Erases the enveloppe effect
		xor A
		ld (PSG_REG_BAK+13),A
		ld (PSG_REG_INT+13),A
		// LD		(_ENVOLVENTE_BACK),A	// Resets the envelope backup
		jr LOCALIZA_NOTA
	COM_EFECTO:
		bit 1,A	// Sound effect
		jr Z,COM_ENVOLVENTE
		inc HL
		ld A,(HL)
		inc HL
		ld (IX+POINTER_A-POINTER_A+0),L
		ld (IX+POINTER_A-POINTER_A+1),H
		call INICIA_SONIDO
		ret
	COM_ENVOLVENTE:
		bit 2,A
		ret Z	// Ignore - Error
		inc HL
		ld A,(HL)	// Load envelope code
		ld (ENVOLVENTE),A
		inc HL
		ld (IX+POINTER_A-POINTER_A+0),L
		ld (IX+POINTER_A-POINTER_A+1),H
		ld L,C
		ld H,B
		ld (HL),0b00010000	// Turn on enveloppe effect
		jr LOCALIZA_NOTA
	LNJP0:
		ld A,(HL)
		inc HL
		bit 7,A
		jr Z,NO_FIN_CANAL_A
		bit 0,A
		jr Z,FIN_CANAL_A
	FIN_NOTA_A:
		ld E,(IX+CANAL_A-POINTER_A+0)
		ld D,(IX+CANAL_A-POINTER_A+1)	// Buffer pointer at startup
		ld (IX+POINTER_A-POINTER_A+0),E
		ld (IX+POINTER_A-POINTER_A+1),D
		ld L,(IX+POINTER_DECA-POINTER_A+0)	// Decoder pointer load
		ld H,(IX+POINTER_DECA-POINTER_A+1)
		push BC
		call DECODE_CANAL	// Decodes channel
		pop BC
		ld (IX+POINTER_DECA-POINTER_A+0),L	// Watch pointer decoder
		ld (IX+POINTER_DECA-POINTER_A+1),H
		jp LOCALIZA_NOTA
	FIN_CANAL_A:
		ld HL,+INTERR
		bit 4,(HL)	// Is loop == ON?
		jr NZ,FCA_CONT
		pop AF
		jp WYZ_Stop
	FCA_CONT:
		ld L,(IX+POINTER_L_DECA-POINTER_A+0)	// Initial decoder pointer load
		ld H,(IX+POINTER_L_DECA-POINTER_A+1)
		ld (IX+POINTER_DECA-POINTER_A+0),L
		ld (IX+POINTER_DECA-POINTER_A+1),H
		jr FIN_NOTA_A
	NO_FIN_CANAL_A:
		ld (IX+POINTER_A-POINTER_A+0),L	// (POINTER_A_B_C)=HL GUARDA PUNTERO
		ld (IX+POINTER_A-POINTER_A+1),H
		and A	// No reproduce note yes note=0
		jr Z,FIN_RUTINA
		bit 6,A	// Silence?
		jr Z,NO_SILENCIO_A
		ld A,(BC)
		and 0b00010000
		jr NZ,SILENCIO_ENVOLVENTE
		xor A
		ld (BC),A	// Reset volume of the corresponding chip
		ld (IY+0),A
		ld (IY+1),A
		ret
	SILENCIO_ENVOLVENTE:
		ld A,0xFF
		ld (PSG_REG_INT+11),A
		ld (PSG_REG_INT+12),A
		xor A
		ld (PSG_REG_INT+13),A
		ld (IY+0),A
		ld (IY+1),A
		ret
	NO_SILENCIO_A:
		ld (IX+REG_NOTA_A-POINTER_A),A	// Channel note registration
		call NOTA	// Reproduce note
		ld L,(IX+POINTER_P_A0-POINTER_A+0)	// HL=(POINTER_P_A0) RESETEA PAUTA
		ld H,(IX+POINTER_P_A0-POINTER_A+1)
		ld (IX+POINTER_P_A-POINTER_A+0),L	// (POINTER_P_A)=HL
		ld (IX+POINTER_P_A-POINTER_A+1),H
	FIN_RUTINA:
		ret
		// Locates effect
		// IN HL=(_POINTER_P)
	LOCALIZA_EFECTO:
		ld L,(IX+0)	// HL=(_POINTER_P)
		ld H,(IX+1)
		ld A,(HL)
		cp 0b11000010
		jr NZ,LEJP0
		inc HL
		ld A,(HL)
		inc HL
		ld (IX+0),L
		ld (IX+1),H
		call INICIA_SONIDO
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
		ld HL,(POINTER_DECP)	// Decoder pointer load
		push BC
		call DECODE_CANAL	// Decodes channel
		pop BC
		ld (POINTER_DECP),HL	// Check pointer decoder
		jp LOCALIZA_EFECTO
	FIN_CANAL_P:
		ld HL,(POINTER_L_DECP)	// Initial decoder pointer load
		ld (POINTER_DECP),HL
		jr FIN_NOTA_P
	NO_FIN_CANAL_P:
		ld (IX+0),L	// (POINTER_A_B_C)=HL GUARDA PUNTERO
		ld (IX+1),H
		ret
		// 3-channel pattern
		// IN->(IX): Leading edge of the pattern
		// (HL): Volume register
		// (IY): Frequency records
		// ---- Pattern format
		// -- Pattern byte [0]
		// 7 6 5 4 3 2 1 0
		// │ │ │ │ └─┴─┴─┴── Volume
		// │ │ │ └────────── Ornament
		// │ │ └──────────── Octave+1
		// │ └────────────── Octave-1
		// └──────────────── Loop
		// -- Pattern byte [1]
		// 7 6 5 4 3 2 1 0
		// └─┴─┴─┴── Pitch/note
	PAUTA:
		bit 4,(HL)	// If the envelope is activated, no pattern is active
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
		bit 7,A	// Loop / all other bits are unaffected
		jr Z,PCAJP0
		and 0b00011111	// Maximum loop pattern (0,32)X2!!! -> For ornaments
		rlca	// X2
		ld D,0
		ld E,A
		sbc HL,DE
		ld A,(HL)
	PCAJP0:
		bit 6,A	// Octave -1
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
		bit 5,A	// Octave +1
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
		jr NZ,PCAJP6	// Selected ornaments
		inc HL	// ______________________ FUNCION PITCH DE FRECUENCIA__________________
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
	PCAJP6:
		inc HL	// ______________________ FUNCION ORNAMENTOS__________________
		push HL
		push AF
		ld A,(IX+REG_NOTA_A-POINTER_P_A)	// RECUPERA REGISTRO DE NOTA EN EL CANAL
		ld E,(HL)
		adc E	// +- NOTA
		call TABLA_NOTAS
		pop AF
	ORNMJP1:
		pop HL
		inc HL
		ld (IX+0),L
		ld (IX+1),H
#if (WYZ_CHANNELS == WYZ_6CH)
	PCAJP5:
		pop HL
		ld B,(IX+VOL_INST_A-POINTER_P_A)	// VOLUMEN RELATIVO
		add B
		jp P,PCAJP7
		ld A,1	// NO SE EXTIGUE EL VOLUMEN
	PCAJP7:
		and 0b00001111	// VOLUMEN FINAL MODULADO
		ld (HL),A
#else
	PCAJP5:
		pop HL
		and 15
		ld C,A
		ld A,(IX+VOL_INST_A-POINTER_P_A)	// VOLUMEN RELATIVO
		bit 4,A
		jr Z,PCAJP9
		or 0xF0
	PCAJP9:
		add A,C
		jp P,PCAJP7
		ld A,1	// NO SE EXTINGUE EL VOLUMEN
	PCAJP7:
		cp 15
		jp M,PCAJP8
		ld A,15
	PCAJP8:
		ld (HL),A
#endif
		ret
		// NOTA : REPRODUCE UNA NOTA
		// IN (A)=CODIGO DE LA NOTA
		// (IY)=REGISTROS DE FRECUENCIA
	NOTA:
		ld L,C
		ld H,B
		bit 4,(HL)
		ld B,A
		jr NZ,EVOLVENTES
		ld A,B
	TABLA_NOTAS:
		ld HL,(g_WYZ_NoteTable)	// BUSCA FRECUENCIA
		call EXT_WORD
		ld (IY+0),L
		ld (IY+1),H
		ret
		// IN (A)=CODIGO DE LA ENVOLVENTE
		// (IY)=REGISTRO DE FRECUENCIA
	EVOLVENTES:
		ld HL,(g_WYZ_NoteTable)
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
		ld DE,0x0000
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
		// AND	A			// 1/2
		rr D
		rr E
	CRTBC0:
		// AND	A			// 1/4 - 1/8 - 1/16
		rr D
		rr E
		djnz CRTBC0
		ld A,E
		ld (PSG_REG_INT+11),A
		ld A,D
		and 0b00000011
		ld (PSG_REG_INT+12),A
		pop BC
		pop AF	// SELECCION FORMA DE ENVOLVENTE
		rra
		and 0b00000110	// 0x08,0x0A,0x0C,0x0E
		add 8
		ld (PSG_REG_INT+13),A
		ld (ENVOLVENTE_BACK),A
		ret
		// EXTRAE UN WORD DE UNA TABLA
		// IN:(HL)=DIRECCION TABLA
		// (A)= POSICION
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
		// TABLA DE DATOS DEL SELECTOR DEL CANAL DE EFECTOS DE RITMO
	TABLA_DATOS_CANAL_SFX:
		.dw SELECT_CANAL_A,SELECT_CANAL_B,SELECT_CANAL_C
		// BYTE 0:_SFX_L
		// BYTE 1:_SFX_H
		// BYTE 2:_SFX_V
		// BYTE 3:_SFX_MIX
	SELECT_CANAL_A:
		.dw PSG_REG_BAK+0,PSG_REG_BAK+1,PSG_REG_BAK+8
		.db 0b10110001
	SELECT_CANAL_B:
		.dw PSG_REG_BAK+2,PSG_REG_BAK+3,PSG_REG_BAK+9
		.db 0b10101010
	SELECT_CANAL_C:
		.dw PSG_REG_BAK+4,PSG_REG_BAK+5,PSG_REG_BAK+10
		.db 0b10011100
	__endasm;
}
