// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// Common part of the unpackers to VRAM
//─────────────────────────────────────────────────────────────────────────────
#pragma once

#include "core.h"

//=============================================================================
// OPTIONS VALIDATION
//=============================================================================

// COMPRESS_VRAM_ADDR
#ifndef COMPRESS_VRAM_ADDR
	#warning COMPRESS_VRAM_ADDR is not defined in "msxgl_config.h"! Default value will be used: VDP_VRAM_ADDR_14
	#define COMPRESS_VRAM_ADDR			VDP_VRAM_ADDR_14
#endif

// COMPRESS_DI_MODE
#ifndef COMPRESS_DI_MODE
	#warning COMPRESS_DI_MODE is not defined in "msxgl_config.h"! Default value will be used: COMPRESS_DI_LOOP
	#define COMPRESS_DI_MODE			COMPRESS_DI_LOOP
#endif

// COMPRESS_WRITE_MODE
#ifndef COMPRESS_WRITE_MODE
	#warning COMPRESS_WRITE_MODE is not defined in "msxgl_config.h"! Default value will be used: COMPRESS_WRITE_SAFE
	#define COMPRESS_WRITE_MODE			COMPRESS_WRITE_SAFE
#endif

//=============================================================================
// DEFINES
//=============================================================================

// The programs for MSX2 and later reach the 128 KB of VRAM. The ones that also
// run on MSX1 reach the first 16 KB.
#if (MSX_VERSION & MSX_1)
	#define UNPACK_VRAM_128K			FALSE
#else
	#define UNPACK_VRAM_128K			TRUE
#endif

#if ((COMPRESS_VRAM_ADDR == VDP_VRAM_ADDR_17) && !(UNPACK_VRAM_128K))
	#error COMPRESS_VRAM_ADDR = VDP_VRAM_ADDR_17 needs a program for MSX2 or later
#endif

// Define <name>_UnpackToVRAM according to COMPRESS_VRAM_ADDR
#if (COMPRESS_VRAM_ADDR == VDP_VRAM_ADDR_17)
	#define UNPACK_TO_VRAM(name) \
		inline void name##_UnpackToVRAM(const void* source, u16 destLow, u8 destHigh) { name##_UnpackToVRAM_128K(source, destLow, destHigh); }
#else
	#define UNPACK_TO_VRAM(name) \
		inline void name##_UnpackToVRAM(const void* source, u16 dest) { name##_UnpackToVRAM_16K(source, dest); }
#endif

// Declare the functions of an unpacker that uses this module
#if (UNPACK_VRAM_128K)
	#define UNPACK_VRAM_FUNCTIONS(name) \
		void name##_UnpackToVRAM_128K(const void* source, u16 destLow, u8 destHigh); \
		inline void name##_UnpackToVRAM_16K(const void* source, u16 dest) { name##_UnpackToVRAM_128K(source, dest, 0); } \
		UNPACK_TO_VRAM(name)
	#define UNPACK_VRAM_DEFINE(name)	__NAKED void name##_UnpackToVRAM_128K(const void* source, u16 destLow, u8 destHigh)
#else
	#define UNPACK_VRAM_FUNCTIONS(name) \
		void name##_UnpackToVRAM_16K(const void* source, u16 dest); \
		UNPACK_TO_VRAM(name)
	#define UNPACK_VRAM_DEFINE(name)	__NAKED void name##_UnpackToVRAM_16K(const void* source, u16 dest)
#endif
