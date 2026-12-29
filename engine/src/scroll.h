// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄▄                ▄▄  ▄▄ 
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ▀█▄  ▄█▀▀ ██▄▀ ▄█▀▄ ██  ██  
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▄▄█▀ ▀█▄▄ ██   ▀█▄▀ ▀█▄ ▀█▄ 
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘  
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
#pragma once

//=============================================================================
// INCLUDES
//=============================================================================

#include "core.h"
#include "vdp.h"

//=============================================================================
// DEFINES
//=============================================================================

// Address of the source map data
extern u16 g_Scroll_Map;

#if (SCROLL_HORIZONTAL)
// Horizontal offset (in pixel)
extern u16 g_Scroll_OffsetX;
// Horizontal offset (in tiles)
extern u8 g_Scroll_TileX;
#endif

#if (SCROLL_VERTICAL)
// Vertical offset (in pixel)
extern u16 g_Scroll_OffsetY;
// Vertical offset (in tiles)
extern u8 g_Scroll_TileY;
#endif

#if (SCROLL_ADJUST)
extern u8 g_Scroll_Adjust;
#endif

//=============================================================================
// FUNCTIONS
//=============================================================================

// Function: Scroll_Initialize
// Initialize scrolling module.
//
// Parameters:
//   map - Address of the tilemap used to render the scrolling background. 
//
// Return:
//   First free sprite index (Scroll module reserve several sprites if mask option is activted).
u8 Scroll_Initialize(u16 map);

#if (SCROLL_HORIZONTAL)
// Function: Scroll_SetOffsetH
// Set scrolling horizontal offset
//
// Parameters:
//   offset - Horizontal scrolling offset (in pixels)
void Scroll_SetOffsetH(i8 offset);
#endif

#if (SCROLL_VERTICAL)
// Function: Scroll_SetOffsetV
// Set scrolling vertical offset
//
// Parameters:
//   offset - Vertical scrolling offset (in pixels)
void Scroll_SetOffsetV(i8 offset);
#endif

#if ((SCROLL_ADJUST) && (SCROLL_ADJUST_SPLIT))
// Function: Scroll_HBlankAdjust
// Adjust screen offset. Function to be called in the H-Blank handler
//
// Parameters:
//   adjust - Ajust step
//            0: Frame start
//            1: Scrolling adjust
//            2: No more adjust
void Scroll_HBlankAdjust(u8 adjust);
#endif

// Function: Scroll_Prepare
// Prepare the next adjustment and name table in RAM without touching the VDP.
// Call during the visible frame when a short VBlank commit is required.
void Scroll_Prepare();

// Function: Scroll_PrepareSAT
// Scroll_Prepare(), then place the mask sprites in a RAM shadow sprite
// attribute table to be published by Scroll_UpdateWithSAT().
//
// Parameters:
//   sat - Complete sprite attribute table prepared in RAM.
void Scroll_PrepareSAT(VDP_Sprite* sat);

// Function: Scroll_Update
// Update scrolling module
void Scroll_Update();

// Function: Scroll_UpdateWithSAT
// Update scrolling and atomically publish a RAM shadow sprite attribute table
// before any potentially long name-table transfer.
//
// Parameters:
//   sat   - Complete sprite attribute table prepared in RAM.
//   count - Number of consecutive entries to copy, including the terminator.
void Scroll_UpdateWithSAT(VDP_Sprite* sat, u8 count);
