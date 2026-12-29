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
#pragma once

#include "arkos.h"

//=============================================================================
// FUNCTIONS
//=============================================================================

// Function: AKYDarky_Play
// Initialize music and start playback
//
// Paramaters:
//   num	- Sub-music number if the AKG contain several musics (otherwise set to 0)
//   data	- Pointer to the music data (data must be export to be replayed at this exact location)
//            Check Arkos Tracker documentation for more details: https://www.julien-nevo.com/arkostracker
void AKYDarky_Play(const void* data);

// Function: AKYDarky_Update
// Decode a music frame and update the PSG
bool AKYDarky_Update();

#if (AKY_USE_SFX)
// Function: AKYDarky_InitSFX
// Initialize sound effects. It MUST be called at any time before a first sound effect is triggered.
// It doesn't matter whether a song is playing or not, but AKYDarky_Play stops the sound effects.
// Note: The sound effects are mixed into the music by AKYDarky_Update, on the second PSG of the cartridge
// Note: AKY_USE_SFX need to be set to TRUE to use this function
//
// Paramaters:
//   data	- Address to the sound effects data (data must be export to be used at this exact location)
//
// Return:
//   Number of sound effects in the bank
u8 AKYDarky_InitSFX(const void* data);

// Function: AKYDarky_PlaySFX
// Plays a sound effect. If a previous one was already playing on the same channel, it is replaced.
// Note: AKY_USE_SFX need to be set to TRUE to use this function
//
// Paramaters:
//   sfx	- Sound effect number (first one is ARKOS_SFX_START_IDX)
//   chan	- The channel where to play the sound effect (0, 1, 2; or ARKOS_CHANNEL_A, ARKOS_CHANNEL_B, ARKOS_CHANNEL_C)
//   vol	- Inverted volume (0 = full volume, 16 = no sound). Hardware sounds are also lowered.
void AKYDarky_PlaySFX(u8 sfx, u8 chan, u8 vol);

// Function: AKYDarky_StopSFX
// Stops a sound effect. Nothing happens if there was no sound effect.
// Note: AKY_USE_SFX need to be set to TRUE to use this function
//
// Paramaters:
//   chan	- The channel where to stop the sound effect (0, 1, 2; or ARKOS_CHANNEL_A, ARKOS_CHANNEL_B, ARKOS_CHANNEL_C)
void AKYDarky_StopSFX(u8 chan);
#endif // (AKY_USE_SFX)
