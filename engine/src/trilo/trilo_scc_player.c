// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │  ▄▄▄▄      ▄  ▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │   ██  ██▄▀ ▄  ██  ▄█▀▄
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │   ██  ██   ██ ▀█▄ ▀█▄▀
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// Trilo Tracker SCC replayer
//
// Trilo Tracker and the Z80 players are coded and designed by Cornelisser.
//─────────────────────────────────────────────────────────────────────────────
#include "trilo_scc_player.h"
#include "asm.h"

//=============================================================================
// READ-ONLY DATA
//=============================================================================

//=============================================================================
// MEMORY DATA
//=============================================================================

const void* g_TriloSCC_ToneTable;
const void* g_TriloSFX_Bank;
const void* g_TriloSFX_WaveTable;
u8 g_TriloSCC_Freq;

//=============================================================================
// FUNCTIONS
//=============================================================================

//-----------------------------------------------------------------------------
// Initialize replayer data. Only call this on start-up.
__NAKED void TriloSCC_Initialize()
{
	__asm
		push ix
		// clear RAM (first KB only)
		ld hl,+replay_ram_end-1	// size of the replayer RAM - 1 (its labels are in trilo_scc_player.asm)
		ld de,+replay_ram_start
		or a
		sbc hl,de
		ld b,h
		ld c,l
		ld hl,+replay_ram_start
		ld de,+replay_ram_start+1
		ld (hl),0
		ldir
		// ---	replay_init
		// Initialize replayer data
		// Only call this on start-up
		// Input: none
		call replay_init
		// Set the default PSG note table
		ld hl,+TRACK_ToneTable_PSG
		ld (g_TriloSCC_ToneTable),hl
		pop ix
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Stop/Restart music playback.
__NAKED void TriloSCC_Pause()
{
	__asm
		push ix
		// ---	replay_pause
		// Stop/Restart music playback
		// Input: none
		call replay_pause
		pop ix
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Fade out the music. Once the sound is silence the replayer is paused.
__NAKED void TriloSCC_FadeOut(u8 speed)
{
	// speed: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// speed
		push ix
		// ---	replay_fade_out
		// Fade out the music.
		// Once the sound is silence the replayer is paused.
		// in: [A] fade speed (1 - 255)
		call replay_fade_out
		pop ix
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Set the main volume for the SCC chip.
// This enables for setting the balance between SCC and PSG as some MSX models default balance differs.
__NAKED void TriloSCC_SetBalanceSCC(u8 vol)
{
	// vol: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// vol
		push ix
		// ---	replay_set_SCC_balance
		// Set the main volume for the SCC chip. This enables for
		// setting the balance between SCC and PSG as some MSX models
		// default balance differs.
		// in: [A] master volume (0-7) 0=halve volume, 8=full volume.
		call replay_set_SCC_balance
		pop ix
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Set the main volume for the PSG chip.
// This enables for setting the balance between SCC and PSG as some MSX models default balance differs.
__NAKED void TriloSCC_SetBalancePSG(u8 vol)
{
	// vol: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// vol
		push ix
		// ---	replay_set_PSG_balance
		// Set the main volume for the PSG chip. This enables for
		// setting the balance between SCC and PSG as some MSX models
		// default balance differs.
		// in: [A] master volume (0-7) 0=halve volume, 8=full volume.
		call replay_set_PSG_balance
		pop ix
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Initialize a music for playback.
__NAKED void TriloSCC_LoadMusic(const void* addr)
{
	// addr: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld l,(iy+2)
		ld h,(iy+3)	// addr
		push ix
		// ---	replay_loadsong
		// Initialize a song for playback
		// Input [HL] points to start song
		call replay_loadsong
		pop ix
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Set mixer values to silent.
__NAKED void TriloSCC_Silent()
{
	__asm
		push ix
		// Set mixer values to silent.
		call replay_play_no
		pop ix
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Decode music data and process instruments and effects.
__NAKED void TriloSCC_Update()
{
	__asm
		push ix
		ld a,0x3F	// enable SCC
		ld (0x9000),a
		// ---	replay_play
		// Decode music data and process instruments and effects.
		// Music chip registers will be prepared for replay_route
		// Input none
		call replay_play
		ld a,(g_Bank2Segment)	// disable SCC
		ld (0x9000),a
		pop ix
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Output the data to the CHIP registers
__NAKED void TriloSCC_Apply()
{
	__asm
		push ix
		ld a,0x3F	// enable SCC
		ld (0x9000),a
		// ---replay_route
		// Output the data to the CHIP registers
		call replay_route
		ld a,(g_Bank2Segment)	// disable SCC
		ld (0x9000),a
		pop ix
		ret
	__endasm;
}


//-----------------------------------------------------------------------------
// Initialise the sfx player. Sets initial priorities, volume balancce and initial SCC waveform.
__NAKED void TriloSFX_Initialize()
{
	__asm
		// ===========================================================
		// ---	ttsfx_init
		// Initialise the sfx player. Sets initial priorities, volume
		// balancce and initial SCC waveform.
		// ===========================================================
		call ttsfx_init
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Set the main SFX volume for the SCC chip.
__NAKED void TriloSFX_SetBalanceSCC(u8 vol)
{
	// vol: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// vol
		// ===========================================================
		// ---	ttsfx_scc_balance
		// Set the main SFX volume for the SCC chip.
		// in: [A] master volume (0-15) 0=silenced, 15=full volume.
		// ===========================================================
		call ttsfx_scc_balance
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Set the main SFXvolume for the PSG chip.
__NAKED void TriloSFX_SetBalancePSG(u8 vol)
{
	// vol: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// vol
		// ===========================================================
		// ---	ttsfx_psg_balance
		// Set the main SFXvolume for the PSG chip.
		// in: [A] master volume (0-15) 0=silenced, 15=full volume.
		// ===========================================================
		call ttsfx_psg_balance
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Start a new SFX.
__NAKED void TriloSFX_Play(u8 sfx, u8 prio)
{
	// sfx: (SP+2), prio: (SP+4)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// sfx
		ld l,(iy+4)	// prio
		// ===========================================================
		// --- Start a new SFX
		// --- Input B -> sfx number
		// --- Input C -> priority 0 = lowest, 255 is highest
		// ===========================================================
		ld b,a
		ld c,l
		call ttsfx_start
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Decode SFX streams.
__NAKED void TriloSFX_Update()
{
	__asm
		// ===========================================================
		// Play both sfx streams
		// ===========================================================
		call ttsfx_play
		ret
	__endasm;
}
