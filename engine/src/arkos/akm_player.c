// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄       ▄▄            
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██▄█ ██▄▀ ██▄▀ ▄█▀▄  ██▀
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ██ █ ██   ██ █ ▀█▄▀ ▄██ 
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// Arkos AKM replayer (Minimalist)
//
// Arkos Tracker and the Z80 players are coded and designed by Julien Névo a.k.a Targhan/Arkos.
//  https://www.julien-nevo.com/arkostracker/index.php/credits/
//─────────────────────────────────────────────────────────────────────────────
#include "akm_player.h"
#include "asm.h"

bool g_AKM_Playing = FALSE;
bool g_AKM_EndOfSong;

//-----------------------------------------------------------------------------
// Initialize music and start playback
__NAKED void AKM_Play(u8 sng, const void* data)
{
	// sng: (SP+2), data: (SP+4)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// sng
		ld e,(iy+4)
		ld d,(iy+5)	// data
		ex de,hl
		// Initializes the player.
		// IN:    HL = music address.
		// A = subsong index (>=0).
		push ix
		call PLY_AKM_INIT
		pop ix
		ld a,+TRUE
		ld (g_AKM_Playing),a
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Stop music playback
__NAKED void AKM_Stop()
{
	__asm
		xor a
		ld (g_AKM_Playing),a
		// Stops the music. This code can be removed if you don't intend to stop it!
		push ix
		ARKOS_INT_DISABLE
		call PLY_AKM_STOP
		ARKOS_INT_ENABLE
		pop ix
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Decode a music frame and update the PSG
__NAKED bool AKM_Update()
{
	__asm
		ld a,(g_AKM_Playing)
		or a
		jp z,AKM_Update_ret
		xor a
		ld (g_AKM_EndOfSong),a
		// Plays one frame of the subsong.
		push ix
		ARKOS_INT_DISABLE
		call PLY_AKM_PLAY
		ARKOS_INT_ENABLE
		pop ix
		ld a,(g_AKM_EndOfSong)
		ld l,a
		ld h,0
		ret
	AKM_Update_ret:
		ld l,a
		ld h,0
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Initializes the sound effects. It MUST be called at any times before a first sound effect is triggered.
// It doesn't matter whether the song is playing or not, or if it has been initialized or not.
//
// Paramaters:
//   data	- Address to the sound effects data.
__NAKED u8 AKM_InitSFX(const void* data)
{
	// data: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld l,(iy+2)
		ld h,(iy+3)	// data
		// Initializes the sound effects. It MUST be called at any times before a first sound effect is triggered.
		// It doesn't matter whether the song is playing or not, or if it has been initialized or not.
		// IN:    HL = Address to the sound effects data.
		call PLY_AKM_INITSOUNDEFFECTS
		ld a,+TRUE
		ld (g_AKM_Playing),a
		ld a,(hl)	// Inchanged by Arkos routine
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
__NAKED void AKM_PlaySFX(u8 sfx, u8 chan, u8 vol)
{
	// sfx: (SP+2), chan: (SP+4), vol: (SP+6)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// sfx
		ld l,(iy+4)	// chan
		ld b,(iy+6)	// vol
		ld c,l
#if (ARKOS_SFX_START_IDX == 0)
		inc a
#endif
		// Plays a sound effect. If a previous one was already playing on the same channel, it is replaced.
		// This does not actually plays the sound effect, but programs its playing.
		// The music player, when called, will call the PLY_AKM_PlaySoundEffectsStream method below.
		// IN:    A = Sound effect number (>0!).
		// C = The channel where to play the sound effect (0, 1, 2).
		// B = Inverted volume (0 = full volume, 16 = no sound). Hardware sounds are also lowered.
		call PLY_AKM_PLAYSOUNDEFFECT
		ret
	__endasm;
}


//-----------------------------------------------------------------------------
// Stops a sound effect. Nothing happens if there was no sound effect.
//
// Paramaters:
//   chan	- The channel where to stop the sound effect (0, 1, 2).
__NAKED void AKM_StopSFX(u8 chan)
{
	// chan: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)	// chan
		// Stops a sound effect. Nothing happens if there was no sound effect.
		// IN:    A = The channel where to stop the sound effect (0, 1, 2).
		call PLY_AKM_STOPSOUNDEFFECTFROMCHANNEL
		ret
	__endasm;
}
