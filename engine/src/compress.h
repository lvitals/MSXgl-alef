// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
#pragma once

//=============================================================================
// INCLUDES
//=============================================================================

#include "core.h"
#include "compress/unpack_vram.h"

//=============================================================================
// RLEp
//=============================================================================
#if (COMPRESS_USE_RLEP)

// COMPRESS_USE_RLEP_MASK
#ifndef COMPRESS_USE_RLEP_MASK
	#warning COMPRESS_USE_RLEP_MASK is not defined in "msxgl_config.h"! Default value will be used: FALSE
	#define COMPRESS_USE_RLEP_MASK		FALSE
#endif

#if (COMPRESS_USE_RLEP_DEFAULT)
	#define RLEP_DEFAULT_SET	u8 def = *src++;
	#define RLEP_DEFAULT_GET	def
#else
	#define RLEP_DEFAULT_SET
	#define RLEP_DEFAULT_GET	0
#endif

#if (COMPRESS_USE_RLEP_FIXSIZE)
	#define RLEP_FIXSIZE_PARAM	, u8 size
	#define RLEP_FIXSIZE_WHILE	while (((u16)dst - start) < size)
#else
	#define RLEP_FIXSIZE_PARAM
	#define RLEP_FIXSIZE_WHILE	while (*src != 0)
#endif

//-----------------------------------------------------------------------------
// RLEp Chunk Header
//-----------------------------------------------------------------------------
//	7	6	5	4	3	2	1	0
//	T1	T0	C5	C4	C3	C2	C1	C0	
//	│	│	└───┴───┴───┴───┴───┴── Count (0-63). Must be increment to get the right value.
//	└───┴────────────────────────── Type (0-3). 
//									0: A sequence of zeros.
//									1: A sequence of a given 1 byte (provided after the header).
//									2: A sequence of a given 2 bytes (provided after the header).
//									   With COMPRESS_USE_RLEP_MASK: 6 bytes from 2 given ones; from bit 5 to bit 0, each
//									   bit of the count selects the first (0) or the second (1).
//									3: A sequence of uncompressed data (provided after the header).

// Function: RLEp_UnpackToRAM
// Unpack RLEp compressed data to memory
//
// Parameters:
//   src - Source data
//   dst - Destination data in RAM
//   size - Size of the data to unpack (only if COMPRESS_USE_RLEP_FIXSIZE is defined)
//
// Return:
//   Unpacked data size
u16 RLEp_UnpackToRAM(const u8* src, u8* dst RLEP_FIXSIZE_PARAM);

#if !(COMPRESS_USE_RLEP_FIXSIZE) // The data must have their terminator
// Function: RLEp_UnpackToVRAM
// Unpack RLEp compressed data directly to VRAM. The parameters depend on COMPRESS_VRAM_ADDR:
// > RLEp_UnpackToVRAM(source, dest)               VDP_VRAM_ADDR_14
// > RLEp_UnpackToVRAM(source, destLow, destHigh)  VDP_VRAM_ADDR_17 (not on MSX1)
// The functions RLEp_UnpackToVRAM_16K and, but on MSX1, RLEp_UnpackToVRAM_128K do not depend on the option.
//
// Paramaters:
//   source   - Address of the source data.
//   dest     - Address of unpack destination in the first 16 KB of VRAM.
//   destLow  - Lower part (16 bits) of the address in the 128 KB of VRAM.
//   destHigh - Higher part (bit 16) of this address.
UNPACK_VRAM_FUNCTIONS(RLEp)
#endif // !(COMPRESS_USE_RLEP_FIXSIZE)

#endif // (COMPRESS_USE_RLEP)
