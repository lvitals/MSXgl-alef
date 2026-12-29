// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │  ▄▄▄▄ ▄▄ ▄  ▄▄ 
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │   ▄█▀ ▀█▄▀ █ ██
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ██▄▄ ██ █ ▀▄█▀
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// ZX0 decoder by Einar Saukas & Urusergi
//  "Standard" version (68 bytes only)
//  https://github.com/einar-saukas/ZX0/blob/main/z80/dzx0_standard.asm
//─────────────────────────────────────────────────────────────────────────────
#pragma once

#include "core.h"
#include "compress/unpack_vram.h"

//-----------------------------------------------------------------------------
// OPTIONS VALIDATION
//-----------------------------------------------------------------------------

// ZX0_MODE
#ifndef ZX0_MODE
	#warning ZX0_MODE is not defined in "msxgl_config.h"! Default value will be used: ZX0_MODE_STANDARD
	#define ZX0_MODE					ZX0_MODE_STANDARD
#endif

//-----------------------------------------------------------------------------
// FUNCTIONS
//-----------------------------------------------------------------------------

// Function: ZX0_UnpackToRAM
// Unpack ZX0 compressed data to a RAM buffer
//
// Paramaters:
//   source	- Address of the source data.
//   dest	- Address of unpack destination in RAM.
void ZX0_UnpackToRAM(const void* source, void* dest);

// Function: ZX0_UnpackToVRAM
// Unpack ZX0 compressed data directly to VRAM. The parameters depend on COMPRESS_VRAM_ADDR:
// > ZX0_UnpackToVRAM(source, dest)               VDP_VRAM_ADDR_14
// > ZX0_UnpackToVRAM(source, destLow, destHigh)  VDP_VRAM_ADDR_17 (not on MSX1)
// The functions ZX0_UnpackToVRAM_16K and, but on MSX1, ZX0_UnpackToVRAM_128K do not depend on the option.
//
// Paramaters:
//   source   - Address of the source data.
//   dest     - Address of unpack destination in the first 16 KB of VRAM.
//   destLow  - Lower part (16 bits) of the address in the 128 KB of VRAM.
//   destHigh - Higher part (bit 16) of this address.
UNPACK_VRAM_FUNCTIONS(ZX0)
