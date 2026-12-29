// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// RLE4 unpacker. The packer is msxzip -rle4
// Runs of 4-bit values, the high one of each byte first. [NNNNVVVV] = N times V (1-15), [00] = end
//─────────────────────────────────────────────────────────────────────────────
#pragma once

#include "core.h"
#include "compress/unpack_vram.h"

// Function: RLE4_UnpackToRAM
// Unpack RLE4 compressed data to a RAM buffer
//
// Paramaters:
//   source	- Address of the source data.
//   dest	- Address of unpack destination in RAM.
void RLE4_UnpackToRAM(const void* source, void* dest);

// Function: RLE4_UnpackToVRAM
// Unpack RLE4 compressed data directly to VRAM. The parameters depend on COMPRESS_VRAM_ADDR:
// > RLE4_UnpackToVRAM(source, dest)               VDP_VRAM_ADDR_14
// > RLE4_UnpackToVRAM(source, destLow, destHigh)  VDP_VRAM_ADDR_17 (not on MSX1)
// The functions RLE4_UnpackToVRAM_16K and, but on MSX1, RLE4_UnpackToVRAM_128K do not depend on the option.
//
// Paramaters:
//   source   - Address of the source data.
//   dest     - Address of unpack destination in the first 16 KB of VRAM.
//   destLow  - Lower part (16 bits) of the address in the 128 KB of VRAM.
//   destHigh - Higher part (bit 16) of this address.
UNPACK_VRAM_FUNCTIONS(RLE4)
