// ____________________________ 
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │  ▄▄▄   ▄▄▄  ▄▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██▄▀ ▀█▄  ██  
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ██   ▄▄█▀ ▀█▄█
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// Audio channels information
//─────────────────────────────────────────────────────────────────────────────
#pragma once

//=============================================================================
// DEFINES
//=============================================================================

// Type of an audio channel, given by the <chip>_GetChannelType functions
enum CHANNEL_TYPE
{
	CHANNEL_TYPE_TONE = 0,  // Tone and/or noise generator (PSG, OPNA's SSG)
	CHANNEL_TYPE_WAVETABLE, // Small looped waveform (SCC)
	CHANNEL_TYPE_FM_INST,   // FM instrument
	CHANNEL_TYPE_FM_RHYTHM, // FM or sampled rhythm instrument
	CHANNEL_TYPE_SAMPLE,    // Sample (ADPCM or PCM)
	CHANNEL_TYPE_MAX,
};
