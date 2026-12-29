// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │  ▄▄▄  ▄  ▄▄  ▄▄             ▄▄           
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██▄▀ ▄  ██▀ ██▄  ██ █  ██▀ ██▀ ▄███ ██▄▀
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ██▄▀ ██ ▀█▄ ██▄▀ ▀█▄█ ▄██  ▀█▄ ▀█▄▄ ██
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// Bitbuster 2 - Copyright (c) 2003-2004, 2022 Arjan Bakker
//─────────────────────────────────────────────────────────────────────────────
#pragma once

#include "core.h"
#include "compress/unpack_vram.h"

// Function: Bitbuster2_UnpackToRAM
// Unpack Bitbuster 2 compressed data to a RAM buffer
//
// Paramaters:
//   source	- Address of the source data.
//   dest	- Address of unpack destination in RAM.
void Bitbuster2_UnpackToRAM(const void* source, void* dest);

// Function: Bitbuster2_UnpackToVRAM
// Unpack Bitbuster 2 compressed data directly to VRAM. The parameters depend on COMPRESS_VRAM_ADDR:
// > Bitbuster2_UnpackToVRAM(source, dest)               VDP_VRAM_ADDR_14
// > Bitbuster2_UnpackToVRAM(source, destLow, destHigh)  VDP_VRAM_ADDR_17 (not on MSX1)
// The functions Bitbuster2_UnpackToVRAM_16K and, but on MSX1, Bitbuster2_UnpackToVRAM_128K do not depend on the option.
//
// Paramaters:
//   source   - Address of the source data.
//   dest     - Address of unpack destination in the first 16 KB of VRAM.
//   destLow  - Lower part (16 bits) of the address in the 128 KB of VRAM.
//   destHigh - Higher part (bit 16) of this address.
UNPACK_VRAM_FUNCTIONS(Bitbuster2)
