// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄       ▄▄            
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██▄█ ██▄▀ ██▄▀ ▄█▀▄  ██▀
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ██ █ ██   ██ █ ▀█▄▀ ▄██ 
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// Arkos AKY replayer (Fastest)
//
// Arkos Tracker and the Z80 players are coded and designed by Julien Névo a.k.a Targhan/Arkos.
//  https://www.julien-nevo.com/arkostracker/index.php/credits/
//─────────────────────────────────────────────────────────────────────────────
#include "aky_6ch_player.h"
#include "asm.h"

bool g_AKY6ch_EndOfSong;

//-----------------------------------------------------------------------------
// Initialize music and start playback
__NAKED void AKY6ch_Play(const void* data)
{
	// data: (SP+2)
	__asm
		ld iy,0
		add iy,sp
		ld l,(iy+2)
		ld h,(iy+3)	// data
		// Initializes the player.
		// IN:    HL = music address.
		call PLY_AKY_6CH_INIT
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Decode a music frame and update the PSG
__NAKED bool AKY6ch_Update()
{
	__asm
		xor a
		ld (g_AKY6ch_EndOfSong),a
		// Plays the music. It must have been initialized before.
		// The interruption SHOULD be disabled (DI), as the stack is heavily used.
		push ix
		ARKOS_INT_DISABLE
		call PLY_AKY_6CH_PLAY
		ARKOS_INT_ENABLE
		pop ix
		ld a,(g_AKY6ch_EndOfSong)
		ld l,a
		ld h,0
		ret
	__endasm;
}
