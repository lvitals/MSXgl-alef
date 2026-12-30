// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// RLEb unpacker. The packer is msxzip -rleb
// Runs of bits, for 1-bit graphics (fonts, masks). [N] = number of 0 bits, then of 1 bits,
// and so on (0-255, the bit 7 of each byte first), [00][00] = end
//─────────────────────────────────────────────────────────────────────────────
#pragma once

#include "core.h"
#include "compress/unpack_vram.h"

// Function: RLEb_UnpackToRAM
// Unpack RLEb compressed data to a RAM buffer
//
// Paramaters:
//   source	- Address of the source data.
//   dest	- Address of unpack destination in RAM.
void RLEb_UnpackToRAM(const void* source, void* dest);

// Function: RLEb_UnpackToVRAM
// Unpack RLEb compressed data directly to VRAM. The parameters depend on COMPRESS_VRAM_ADDR:
// > RLEb_UnpackToVRAM(source, dest)               VDP_VRAM_ADDR_14
// > RLEb_UnpackToVRAM(source, destLow, destHigh)  VDP_VRAM_ADDR_17 (not on MSX1)
// The functions RLEb_UnpackToVRAM_16K and, but on MSX1, RLEb_UnpackToVRAM_128K do not depend on the option.
//
// Paramaters:
//   source   - Address of the source data.
//   dest     - Address of unpack destination in the first 16 KB of VRAM.
//   destLow  - Lower part (16 bits) of the address in the 128 KB of VRAM.
//   destHigh - Higher part (bit 16) of this address.
UNPACK_VRAM_FUNCTIONS(RLEb)
