// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄       ▄▄            
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██▄█ ██▄▀ ██▄▀ ▄█▀▄  ██▀
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ██ █ ██   ██ █ ▀█▄▀ ▄██ 
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// Arkos AKY 12 channels replayer
// PSG used: the internal one, the external one (port 10h), then the two of the Darky cartridge
//
// Arkos Tracker and the Z80 players are coded and designed by Julien Névo a.k.a Targhan/Arkos.
//  https://www.julien-nevo.com/arkostracker/index.php/credits/
//─────────────────────────────────────────────────────────────────────────────
#include "aky_12ch_player.h"
#include "asm.h"

bool g_AKY12ch_EndOfSong;

//-----------------------------------------------------------------------------
// Initialize music and start playback
__NAKED void AKY12ch_Play(const void* data)
{
	// data: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld l,(iy+2)
		ld h,(iy+3)	// data
		// Initializes the player.
		// IN:    HL = music address.
		call PLY_AKY_12CH_INIT
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Decode a music frame and update the PSG
__NAKED bool AKY12ch_Update()
{
	__asm
		xor a
		ld (g_AKY12ch_EndOfSong),a
		// Plays the music. It must have been initialized before.
		// The interruption SHOULD be disabled (DI), as the stack is heavily used.
		push ix
		ARKOS_INT_DISABLE
		call PLY_AKY_12CH_PLAY
		ARKOS_INT_ENABLE
		pop ix
		ld a,(g_AKY12ch_EndOfSong)
		ld l,a
		ld h,0
		ret
	__endasm;
}

#if (AKY_USE_SFX)
//-----------------------------------------------------------------------------
// Initialize sound effects. It MUST be called at any time before a first sound effect is triggered.
// It doesn't matter whether a song is playing or not, or even if AKY12ch_Play has been called.
//
// Paramaters:
//   data	- Address to the sound effects data.
__NAKED u8 AKY12ch_InitSFX(const void* data)
{
	// data: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld l,(iy+2)
		ld h,(iy+3)	// data
		// IN:    HL = Address to the sound effects data.
		call PLY_AKY_12CH_INITSOUNDEFFECTS
		ld a,(hl)	// Inchanged by Arkos routine (first byte is num*2)
		srl a
		ld l,a
		ld h,0
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Plays a sound effect. If a previous one was already playing on the same channel, it is replaced.
// This does not actually plays the sound effect, but programs its playing.
//
// Paramaters:
//   sfx	- Sound effect number (>0!).
//   chan	- The channel where to play the sound effect (0, 1, 2).
//   vol	- Inverted volume (0 = full volume, 16 = no sound). Hardware sounds are also lowered.
__NAKED void AKY12ch_PlaySFX(u8 sfx, u8 chan, u8 vol)
{
	// sfx: (SP+2), chan: (SP+4), vol: (SP+6)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// sfx
		ld c,(iy+4)	// chan
		ld b,(iy+6)	// vol
#if (ARKOS_SFX_START_IDX == 0)
		inc a
#endif
		// IN:    A = Sound effect number (>0!).
		// C = The channel where to play the sound effect (0, 1, 2).
		// B = Inverted volume (0 = full volume, 16 = no sound). Hardware sounds are also lowered.
		call PLY_AKY_12CH_PLAYSOUNDEFFECT
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Stops a sound effect. Nothing happens if there was no sound effect.
//
// Paramaters:
//   chan	- The channel where to stop the sound effect (0, 1, 2).
__NAKED void AKY12ch_StopSFX(u8 chan)
{
	// chan: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// chan
		// IN:    A = The channel where to stop the sound effect (0, 1, 2).
		call PLY_AKY_12CH_STOPSOUNDEFFECTFROMCHANNEL
		ret
	__endasm;
}
#endif // (AKY_USE_SFX)
