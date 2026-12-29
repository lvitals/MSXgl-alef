// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// RLE0 unpacker. The packer is msxzip -rle0
// Zero runs and raw data. [1nnnnnnn] = n zeros (1-127), [0nnnnnnn] + n bytes = raw data (1-127), [00] = end
//─────────────────────────────────────────────────────────────────────────────
#pragma once

#include "core.h"
#include "compress/unpack_vram.h"

// Function: RLE0_UnpackToRAM
// Unpack RLE0 compressed data to a RAM buffer
//
// Paramaters:
//   source	- Address of the source data.
//   dest	- Address of unpack destination in RAM.
void RLE0_UnpackToRAM(const void* source, void* dest);

// Function: RLE0_UnpackToVRAM
// Unpack RLE0 compressed data directly to VRAM. The parameters depend on COMPRESS_VRAM_ADDR:
// > RLE0_UnpackToVRAM(source, dest)               VDP_VRAM_ADDR_14
// > RLE0_UnpackToVRAM(source, destLow, destHigh)  VDP_VRAM_ADDR_17 (not on MSX1)
// The functions RLE0_UnpackToVRAM_16K and, but on MSX1, RLE0_UnpackToVRAM_128K do not depend on the option.
//
// Paramaters:
//   source   - Address of the source data.
//   dest     - Address of unpack destination in the first 16 KB of VRAM.
//   destLow  - Lower part (16 bits) of the address in the 128 KB of VRAM.
//   destHigh - Higher part (bit 16) of this address.
UNPACK_VRAM_FUNCTIONS(RLE0)
