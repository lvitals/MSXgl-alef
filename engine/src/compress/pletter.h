// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │  ▄▄▄  ▄▄       ▄▄  ▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██▄▀ ██  ▄███ ██▀ ██▀ ▄███ ██▄▀
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ██   ▀█▄ ▀█▄▄ ▀█▄ ▀█▄ ▀█▄▄ ██
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// Pletter v0.5c - XL2S Entertainment 2008
// Copyright (c) 2002-2003 Team Bomba under MIT License
//─────────────────────────────────────────────────────────────────────────────
#pragma once

#include "core.h"
#include "compress/unpack_vram.h"

// Function: Pletter_UnpackToRAM
// Unpack Pletter compressed data to a RAM buffer
//
// Paramaters:
//   source	- Address of the source data.
//   dest	- Address of unpack destination in RAM.
void Pletter_UnpackToRAM(const void* source, void* dest);

// Function: Pletter_UnpackToVRAM
// Unpack Pletter compressed data directly to VRAM. The parameters depend on COMPRESS_VRAM_ADDR:
// > Pletter_UnpackToVRAM(source, dest)               VDP_VRAM_ADDR_14
// > Pletter_UnpackToVRAM(source, destLow, destHigh)  VDP_VRAM_ADDR_17 (not on MSX1)
// The functions Pletter_UnpackToVRAM_16K and, but on MSX1, Pletter_UnpackToVRAM_128K do not depend on the option.
//
// Paramaters:
//   source   - Address of the source data.
//   dest     - Address of unpack destination in the first 16 KB of VRAM.
//   destLow  - Lower part (16 bits) of the address in the 128 KB of VRAM.
//   destHigh - Higher part (bit 16) of this address.
void Pletter_UnpackToVRAM_16K(const void* source, u16 dest);
#if (UNPACK_VRAM_128K)
void Pletter_UnpackToVRAM_128K(const void* source, u16 destLow, u8 destHigh);
#endif
UNPACK_TO_VRAM(Pletter)
