// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │  ▄▄▄▄ ▄▄ ▄  ▄▄ 
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │   ▄█▀ ▀█▄▀ █ ██
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ██▄▄ ██ █ ▀▄█▀
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// LZ48 decoder by Roudoudou
//  https://www.cpcwiki.eu/forum/programming/lz48-cruncherdecruncher/
//─────────────────────────────────────────────────────────────────────────────
#pragma once

#include "core.h"
#include "compress/unpack_vram.h"

//-----------------------------------------------------------------------------
// OPTIONS VALIDATION
//-----------------------------------------------------------------------------

// LZ48_MODE
#ifndef LZ48_MODE
	#warning LZ48_MODE is not defined in "msxgl_config.h"! Default value will be used: LZ48_MODE_STANDARD
	#define LZ48_MODE					LZ48_MODE_STANDARD
#endif

//-----------------------------------------------------------------------------
// FUNCTIONS
//-----------------------------------------------------------------------------

// Function: LZ48_UnpackToRAM
// Unpack LZ48 compressed data to a RAM buffer
//
// Paramaters:
//   source	- Address of the source data.
//   dest	- Address of unpack destination in RAM.
void LZ48_UnpackToRAM(const void* source, void* dest);

// Function: LZ48_UnpackToVRAM
// Unpack LZ48 compressed data directly to VRAM. The parameters depend on COMPRESS_VRAM_ADDR:
// > LZ48_UnpackToVRAM(source, dest)               VDP_VRAM_ADDR_14
// > LZ48_UnpackToVRAM(source, destLow, destHigh)  VDP_VRAM_ADDR_17 (not on MSX1)
// The functions LZ48_UnpackToVRAM_16K and, but on MSX1, LZ48_UnpackToVRAM_128K do not depend on the option.
//
// Paramaters:
//   source   - Address of the source data.
//   dest     - Address of unpack destination in the first 16 KB of VRAM.
//   destLow  - Lower part (16 bits) of the address in the 128 KB of VRAM.
//   destHigh - Higher part (bit 16) of this address.
UNPACK_VRAM_FUNCTIONS(LZ48)
