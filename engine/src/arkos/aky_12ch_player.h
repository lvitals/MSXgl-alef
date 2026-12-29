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
#pragma once

#include "arkos.h"

//=============================================================================
// FUNCTIONS
//=============================================================================

// Function: AKY12ch_Play
// Initialize music and start playback
//
// Paramaters:
//   data	- Pointer to the music data (data must be export to be replayed at this exact location)
//            Check Arkos Tracker documentation for more details: https://www.julien-nevo.com/arkostracker
void AKY12ch_Play(const void* data);

// Function: AKY12ch_Update
// Decode a music frame and update the PSG
bool AKY12ch_Update();

#if (AKY_USE_SFX)
// Function: AKY12ch_InitSFX
// Initialize sound effects. It MUST be called at any time before a first sound effect is triggered.
// It doesn't matter whether a song is playing or not, but AKY12ch_Play stops the sound effects.
// Note: The sound effects are mixed into the music by AKY12ch_Update, on the second PSG of the Darky
// Note: AKY_USE_SFX need to be set to TRUE to use this function
//
// Paramaters:
//   data	- Address to the sound effects data (data must be export to be used at this exact location)
//
// Return:
//   Number of sound effects in the bank
u8 AKY12ch_InitSFX(const void* data);

// Function: AKY12ch_PlaySFX
// Plays a sound effect. If a previous one was already playing on the same channel, it is replaced.
// Note: AKY_USE_SFX need to be set to TRUE to use this function
//
// Paramaters:
//   sfx	- Sound effect number (first one is ARKOS_SFX_START_IDX)
//   chan	- The channel where to play the sound effect (0, 1, 2; or ARKOS_CHANNEL_A, ARKOS_CHANNEL_B, ARKOS_CHANNEL_C)
//   vol	- Inverted volume (0 = full volume, 16 = no sound). Hardware sounds are also lowered.
void AKY12ch_PlaySFX(u8 sfx, u8 chan, u8 vol);

// Function: AKY12ch_StopSFX
// Stops a sound effect. Nothing happens if there was no sound effect.
// Note: AKY_USE_SFX need to be set to TRUE to use this function
//
// Paramaters:
//   chan	- The channel where to stop the sound effect (0, 1, 2; or ARKOS_CHANNEL_A, ARKOS_CHANNEL_B, ARKOS_CHANNEL_C)
void AKY12ch_StopSFX(u8 chan);
#endif // (AKY_USE_SFX)
