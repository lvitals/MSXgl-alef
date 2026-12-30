// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄▄                ▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ▀█▄  ▄▀██ ▄█▄█ ██▀▄ ██  ▄███
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▄▄█▀ ▀▄██ ██ █ ██▀  ▀█▄ ▀█▄▄
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘                 ▀▀
//  Video sample: MGV player with a double buffer
//─────────────────────────────────────────────────────────────────────────────
// The rules of s_video.mk make the video from datasrc/img/planet.png. Its data
// take several segments of the ROM. Space or the trigger: pause.
//─────────────────────────────────────────────────────────────────────────────

//=============================================================================
// INCLUDES
//=============================================================================
#include "msxgl.h"
#include "mgv/mgv_player.h"
// The segment of the video
#include "s_video_rawdef.h"

//=============================================================================
// DEFINES
//=============================================================================

// The segments are seen in the bank 1
#define VIDEO_BANK					1
#define VIDEO_ADDR					0x8000

//=============================================================================
// VARIABLES
//=============================================================================

bool g_Pause = FALSE;

//=============================================================================
// FUNCTIONS
//=============================================================================

//-----------------------------------------------------------------------------
// H_TIMI interrupt hook
void VBlankHook()
{
	if (!g_Pause)
		MGV_VBlankHandler();
}

//-----------------------------------------------------------------------------
// Events of the video: the segments
void VideoEvent(u8 event)
{
	switch (event)
	{
	case MGV_CMD_END_SEGMENT:
		SET_BANK_SEGMENT(VIDEO_BANK, GET_BANK_SEGMENT(VIDEO_BANK) + 1);
		MGV_Jump((const u8*)VIDEO_ADDR);
		break;

	case MGV_CMD_END_VIDEO: // Loop: the player goes back to the first frame
		SET_BANK_SEGMENT(VIDEO_BANK, PLANET_BIN_SEG);
		break;
	}
}

//-----------------------------------------------------------------------------
// Tell if the key or the trigger is pressed
bool IsPressed()
{
	return IS_KEY_PRESSED(Keyboard_Read(KEY_ROW(KEY_SPACE)), KEY_SPACE)
		|| IS_JOY_PRESSED(Joystick_Read(JOY_PORT_1), JOY_INPUT_TRIGGER_A);
}

//-----------------------------------------------------------------------------
// Program entry point
void main()
{
	VDP_SetMode(VDP_MODE_SCREEN5);
	VDP_EnableDisplay(FALSE);
	VDP_SetColor(0);
	VDP_DisableSprite();
	VDP_ClearVRAM();

	SET_BANK_SEGMENT(VIDEO_BANK, PLANET_BIN_SEG);
	MGV_Initialize(VideoEvent);
	MGV_Play((const void*)(VIDEO_ADDR + PLANET_BIN_REL));

	Bios_SetHookCallback(H_TIMI, VBlankHook);
	VDP_EnableVBlank(TRUE);
	VDP_EnableDisplay(TRUE);

	bool wasPressed = FALSE;
	while (1)
	{
		MGV_Decode();

		bool pressed = IsPressed();
		if (pressed && !wasPressed)
			g_Pause = !g_Pause;
		wasPressed = pressed;
	}
}
