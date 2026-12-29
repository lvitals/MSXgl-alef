// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// PCCM Ninja-Tap Driver v2.0 for MSX (Primary & C-lib routine)
// Copyright 1994 1995 Knight's Chamber, all rights reserved.
// 	Written by Firm Knight.
//─────────────────────────────────────────────────────────────────────────────
#include "ninjatap.h"
#include "system_port.h"
#include "asm.h"

//=============================================================================
// READ-ONLY DATA
//=============================================================================

//=============================================================================
// MEMORY DATA
//=============================================================================

u8 g_NTap_Info;
u8 g_NTap_Buffer[2];
u8 g_NTap_Data[8];
#if (NTAP_USE_PREVIOUS)
u8 g_NTap_Prev[8];
#endif

//=============================================================================
// FUNCTIONS
//=============================================================================

//-----------------------------------------------------------------------------
//
void NTap_BufferToInfo()
{
	g_NTap_Info = g_NTap_Buffer[1];
	if (g_NTap_Buffer[0] & 1)
		g_NTap_Info |= NTAP_TYPE_NINJA << 4;
	if (g_NTap_Buffer[0] & 2)
		g_NTap_Info |= NTAP_TYPE_NINJA << 6;
}

#if (NTAP_DRIVER & NTAP_DRIVER_MSXGL)
//-----------------------------------------------------------------------------
// Check the presence of Ninja Tap in the joystick ports.
u8 NTap_CheckMGL()
{
	__asm
		call MGL_CKNTAP
	__endasm;

	NTap_BufferToInfo();
	return g_NTap_Info;
}
#endif

#if (NTAP_DRIVER & NTAP_DRIVER_GIGAMIX)
//-----------------------------------------------------------------------------
// Check the presence of Ninja Tap in the joystick ports.
u8 NTap_CheckDM()
{
	__asm
		call CKNTAP
	__endasm;

	NTap_BufferToInfo();
	return g_NTap_Info;
}
#endif

#if (NTAP_DRIVER & NTAP_DRIVER_SHINOBI)
//-----------------------------------------------------------------------------
// Check the presence of Ninja Tap in the joystick ports. Danjovic version.
u8 NTap_CheckST()
{
	__asm
		call ST_CHECKPLYRS
		ld a,b
		ld (g_NTap_Info+0),a
	__endasm;

	g_NTap_Buffer[0] = 0;
	if (g_NTap_Info & NTAP_PORT1_MASK)
		g_NTap_Buffer[0] |= 0x01;
	if (g_NTap_Info & NTAP_PORT2_MASK)
		g_NTap_Buffer[0] |= 0x02;

	g_NTap_Buffer[1] = g_NTap_Info & 0x0F;

	return g_NTap_Info;
}
#endif

//-----------------------------------------------------------------------------
// Update the status of all joysticks whether they are connected to a Ninja Tap or directly to the port.
void NTap_Update()
{
	#if (NTAP_USE_PREVIOUS)
	loop (i, 8)
		g_NTap_Prev[i] = g_NTap_Data[i];
	#endif

	__asm
		ld hl,+g_NTap_Data
		call GTNTAP
	__endasm;
}
