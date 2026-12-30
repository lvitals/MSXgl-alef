// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// Light gun calibration
//  A file of its own: only the programs that call it have it
//─────────────────────────────────────────────────────────────────────────────
#include "core.h"
#include "lightgun.h"
#include "system.h"

#if ((LIGHTGUN_DRIVER & LIGHTGUN_PHENIX) && LIGHTGUN_USE_UPDATE && LIGHTGUN_USE_CALIBRATE)

// Frames given to the display to show the white screen
#define LIGHTGUN_CALIB_TIMEOUT		60

//-----------------------------------------------------------------------------
// Wait for a frame then read the light gun
static void LightGun_Phenix_ReadFrame()
{
	Halt();
	g_LightGun_Value = LightGun_Read(g_LightGun_Port);
}

//-----------------------------------------------------------------------------
// Calibrate the Phenix light gun.
bool LightGun_Phenix_Calibrate()
{
	// Set black screen
	g_LightGun_CB(LIGHTGUN_EVENT_CALIB_BLACK);

	// Wait for the trigger, once released
	do LightGun_Phenix_ReadFrame();
	while (LightGun_Phenix_GetTriggerA());
	do LightGun_Phenix_ReadFrame();
	while (!LightGun_Phenix_GetTriggerA());

	// The light of the black screen (the gun aims elsewhere) would be a latency of 1 frame
	bool ret = FALSE;
	if (!LightGun_Phenix_GetLight())
	{
		// Set white screen
		g_LightGun_CB(LIGHTGUN_EVENT_CALIB_WHITE);

		// Count the frames until the light gun sees it
		for (u8 count = 1; count <= LIGHTGUN_CALIB_TIMEOUT; ++count)
		{
			LightGun_Phenix_ReadFrame();
			if (LightGun_Phenix_GetLight())
			{
				LightGun_SetFrameLatency(count);
				ret = TRUE;
				break;
			}
		}
	}

	// The trigger still pressed does not start a detection
	g_LightGun_TrigPrev = TRUE;
	g_LightGun_State = LIGHTGUN_STATE_IDLE;
	g_LightGun_CB(LIGHTGUN_EVENT_GAME);
	return ret;
}

#endif
