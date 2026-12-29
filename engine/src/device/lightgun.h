// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │  ▄▄   ▄       ▄▄   ▄▄      ▄▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██   ▄  ▄▀██ ██▄  ██▀    ██   ██ █ ██▀▄
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ██▄▄ ██  ▀██ ██ █ ▀█▄    ▀█▄█ ▀█▄█ ██ █
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘           ▀▀
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// Light gun driver module
//─────────────────────────────────────────────────────────────────────────────
#pragma once

#include "core.h"
#include "input.h"

//=============================================================================
// OPTIONS VALIDATION
//=============================================================================

// The options are in msxgl_config.h
// LIGHTGUN_DRIVER
#ifndef LIGHTGUN_DRIVER
	#define LIGHTGUN_DRIVER			(LIGHTGUN_ASCII + LIGHTGUN_GUNSTICK + LIGHTGUN_PHENIX)
#endif
// LIGHTGUN_USE_UPDATE
#ifndef LIGHTGUN_USE_UPDATE
	#define LIGHTGUN_USE_UPDATE		TRUE
#endif
// LIGHTGUN_USE_CALIBRATE
#ifndef LIGHTGUN_USE_CALIBRATE
	#define LIGHTGUN_USE_CALIBRATE	TRUE
#endif
// LIGHTGUN_FRAME_DURATION
#ifndef LIGHTGUN_FRAME_DURATION
	#define LIGHTGUN_FRAME_DURATION	2
#endif
// LIGHTGUN_FRAME_LATENCY
#ifndef LIGHTGUN_FRAME_LATENCY
	#define LIGHTGUN_FRAME_LATENCY	4
#endif

//=============================================================================
// DEFINES
//=============================================================================

// ASCII Plus-X Terminator Laser mapping
#define LIGHTGUN_ASCII_TRIGGER		(JOY_INPUT_TRIGGER_B)
#define LIGHTGUN_ASCII_LIGHT		(JOY_INPUT_TRIGGER_A)

// MHT Ingenieros Gun-Stick mapping
#define LIGHTGUN_GUNSTICK_TRIGGER	(JOY_INPUT_TRIGGER_A)
#define LIGHTGUN_GUNSTICK_LIGHT		(JOY_INPUT_DIR_DOWN)

// Phenix Light Gun mapping
#define LIGHTGUN_PHENIX_TRIGGER_A	(JOY_INPUT_TRIGGER_A)
#define LIGHTGUN_PHENIX_TRIGGER_B	(JOY_INPUT_TRIGGER_B)
#define LIGHTGUN_PHENIX_LIGHT_MASK	(0x0F) // 4-bit light intensity
#define LIGHTGUN_PHENIX_LIGHT		(0x08)

#if (LIGHTGUN_DRIVER & LIGHTGUN_PHENIX)

// Light gun detection states
enum LIGHTGUN_STATE_ID
{
	LIGHTGUN_STATE_IDLE = 0,		// Idle
	LIGHTGUN_STATE_DETECT,			// Idle -> Trigger
	LIGHTGUN_STATE_BLACK,			// Trigger -> Black
	LIGHTGUN_STATE_WHITE,			// Black -> White
	LIGHTGUN_STATE_HIT,				// White -> Hit!
//.....................................
	LIGHTGUN_STATE_MAX,
};

// Light gun detection event
enum LIGHTGUN_EVENT_ID
{
	LIGHTGUN_EVENT_REF1 = 0,		// Reference frame (black screen)
	LIGHTGUN_EVENT_DETECT,			// Detection frame (white square)
	LIGHTGUN_EVENT_REF2,			// Reference frame (black screen)
	LIGHTGUN_EVENT_GAME,			// Detection ended (back to the game screen)
	LIGHTGUN_EVENT_HIT,				// Hit occurs
	LIGHTGUN_EVENT_CALIB_BLACK,		// Calibration black frame
	LIGHTGUN_EVENT_CALIB_WHITE,		// Calibration white frame
//.....................................
	LIGHTGUN_EVENT_MAX,
};

// Event callback
typedef void (*LightGun_EventCB)(u8);

// Function to be called if hit occurs
extern LightGun_EventCB g_LightGun_CB;

// Joystick port to check
extern u8 g_LightGun_Port;

// Current lightgun raw value
extern u8 g_LightGun_Value;

// Previous trigger value
extern bool g_LightGun_TrigPrev;

// Light detection counter
extern u8 g_LightGun_Counter;

// Light detection state
extern u8 g_LightGun_State;

// Duration of each step of the detection (in frame count)
extern u8 g_LightGun_Duration;

// Allowed latency for slow LCD screens
extern u8 g_LightGun_Latency;

#endif // (LIGHTGUN_DRIVER & LIGHTGUN_PHENIX)


//=============================================================================
// FUNCTIONS
//=============================================================================

//-----------------------------------------------------------------------------
// Group: Common
//-----------------------------------------------------------------------------

// Function: LightGun_Read
// Read light gun data from the given port.
//
// Parameters:
//   port - Input port to read (INPUT_PORT1 or INPUT_PORT2)
//
// Return:
//   Light gun state (use GetTrigger and GetLight functions to get state information).
inline u8 LightGun_Read(u8 port) { return Joystick_Read(port) & 0x3F; }

//-----------------------------------------------------------------------------
// Group: ASCII Plus-X Terminator Laser
//-----------------------------------------------------------------------------

#if (LIGHTGUN_DRIVER & LIGHTGUN_ASCII)

// Function: LightGun_ASCII_GetTrigger
// Get the trigger status of the ASCII light gun.
//
// Parameters:
//   state - Current state of the light gun (from <LightGun_Read>)
//
// Return:
//   FALSE if the trigger is not pressed.
inline bool LightGun_ASCII_GetTrigger(u8 state) { return (state & LIGHTGUN_ASCII_TRIGGER) == 0; }

// Function: LightGun_ASCII_GetLight
// Get the light status of the ASCII light gun.
//
// Parameters:
//   state - Current state of the light gun (from <LightGun_Read>)
//
// Return:
//   FALSE if the gun don't detect light (not pointing to white image on screen).
inline u8 LightGun_ASCII_GetLight(u8 state) { return (state & LIGHTGUN_ASCII_LIGHT) != 0; }

#endif // (LIGHTGUN_DRIVER & LIGHTGUN_ASCII)

//-----------------------------------------------------------------------------
// Group: MHT Ingenieros Gun-Stick
//-----------------------------------------------------------------------------

#if (LIGHTGUN_DRIVER & LIGHTGUN_GUNSTICK)

// Function: LightGun_GunStick_GetTrigger
// Get the trigger status of the MHT Ingenieros Gun-Stick light gun.
//
// Parameters:
//   state - Current state of the light gun (from <LightGun_Read>)
//
// Return:
//   FALSE if the trigger is not pressed.
inline bool LightGun_GunStick_GetTrigger(u8 state) { return (state & LIGHTGUN_GUNSTICK_TRIGGER) == 0; }

// Function: LightGun_GunStick_GetLight
// Get the light status of the MHT Ingenieros Gun-Stick light gun.
// Parameters:
//   state - Current state of the light gun (from <LightGun_Read>)
//
// Return:
//   FALSE if the gun don't detect light (not pointing to white image on screen).
inline u8 LightGun_GunStick_GetLight(u8 state) { return (state & LIGHTGUN_GUNSTICK_LIGHT) == 0; }

#endif // (LIGHTGUN_DRIVER & LIGHTGUN_GUNSTICK)

//-----------------------------------------------------------------------------
// Group: Phenix Light Gun
//-----------------------------------------------------------------------------

#if (LIGHTGUN_DRIVER & LIGHTGUN_PHENIX)

#if (!LIGHTGUN_USE_UPDATE)

// Function: LightGun_Phenix_GetTriggerA
// Get the trigger A status of the Phenix light gun.
//
// Parameters:
//   state - Current state of the light gun (from <LightGun_Read>)
//
// Return:
//   FALSE if the trigger A is not pressed.
inline bool LightGun_Phenix_GetTriggerA(u8 state) { return (state & LIGHTGUN_PHENIX_TRIGGER_A) == 0; }

// Function: LightGun_Phenix_GetTriggerB
// Get the trigger B status of the Phenix light gun.
//
// Parameters:
//   state - Current state of the light gun (from <LightGun_Read>)
//
// Return:
//   FALSE if the trigger B is not pressed.
inline bool LightGun_Phenix_GetTriggerB(u8 state) { return (state & LIGHTGUN_PHENIX_TRIGGER_B) == 0; }

// Function: LightGun_Phenix_GetLightValue
// Get the light value of the Phenix light gun.
//
// Parameters:
//   state - Current state of the light gun (from <LightGun_Read>)
//
// Return:
//   Detected 4-bit light intensity (0b0000: Black, 0b1111: White)
inline u8 LightGun_Phenix_GetLightValue(u8 state) { return state & LIGHTGUN_PHENIX_LIGHT_MASK; }

// Function: LightGun_Phenix_GetLight
// Get the light status of the Phenix light gun.
//
// Parameters:
//   state - Current state of the light gun (from <LightGun_Read>)
//
// Return:
//   FALSE if the gun don't detect light (not pointing to white image on screen).
inline bool LightGun_Phenix_GetLight(u8 state) { return LightGun_Phenix_GetLightValue(state) >= LIGHTGUN_PHENIX_LIGHT; }

#else // if (LIGHTGUN_USE_UPDATE)

// Function: LightGun_Phenix_GetTriggerA
// Get the trigger A status of the Phenix light gun.
//
// Return:
//   FALSE if the trigger A is not pressed.
inline bool LightGun_Phenix_GetTriggerA() { return (g_LightGun_Value & LIGHTGUN_PHENIX_TRIGGER_A) == 0; }

// Function: LightGun_Phenix_GetTriggerB
// Get the trigger B status of the Phenix light gun.
//
// Return:
//   FALSE if the trigger B is not pressed.
inline bool LightGun_Phenix_GetTriggerB() { return (g_LightGun_Value & LIGHTGUN_PHENIX_TRIGGER_B) == 0; }

// Function: LightGun_Phenix_GetLightValue
// Get the light value of the Phenix light gun.
//
// Return:
//   Detected 4-bit light intensity (0b0000: Black, 0b1111: White)
inline u8 LightGun_Phenix_GetLightValue() { return g_LightGun_Value & LIGHTGUN_PHENIX_LIGHT_MASK; }

// Function: LightGun_Phenix_GetLight
// Get the light status of the Phenix light gun.
//
// Return:
//   FALSE if the gun don't detect light (not pointing to white image on screen).
inline bool LightGun_Phenix_GetLight() { return LightGun_Phenix_GetLightValue() >= LIGHTGUN_PHENIX_LIGHT; }

// Function: LightGun_Phenix_Init
// Initialize the Phenix light gun.
//
// Parameters:
//   cb   - Function to be called when an event occurs (see <LIGHTGUN_EVENT_ID>)
//   port - Joystick port of the light gun (JOY_PORT_1 or JOY_PORT_2)
inline void LightGun_Phenix_Init(LightGun_EventCB cb, u8 port) { g_LightGun_CB = cb; g_LightGun_Port = port; }

// Function: LightGun_Phenix_Update
// Update the Phenix light gun: call it once a frame.
void LightGun_Phenix_Update();

// Function: LightGun_Phenix_GetRaw
// Get current lightgun raw value
inline u8 LightGun_Phenix_GetRaw() { return g_LightGun_Value; }

// Function: LightGun_Phenix_GetCounter
// Get light detection counter
inline u8 LightGun_Phenix_GetCounter() { return g_LightGun_Counter; }

// Function: LightGun_Phenix_GetState
// Get light detection state
inline u8 LightGun_Phenix_GetState() { return g_LightGun_State; }

// Function: LightGun_SetFrameDuration
// Set the duration of each phase of the detection (black, white then black).
//
// Parameters:
//   frame - Number of frames (at least 1; 2 by default)
inline void LightGun_SetFrameDuration(u8 frame) { g_LightGun_Duration = frame; }

// Function: LightGun_GetFrameDuration
// Get the duration of each phase of the detection.
//
// Return:
//   Number of frames
inline u8 LightGun_GetFrameDuration() { return g_LightGun_Duration; }

// Function: LightGun_SetFrameLatency
// Set the time given to the display to show what the program draws.
//
// Parameters:
//   latency - Number of frames (4 by default; <LightGun_Phenix_Calibrate> measures it)
inline void LightGun_SetFrameLatency(u8 latency) { g_LightGun_Latency = latency; }

// Function: LightGun_GetFrameLatency
// Get the time given to the display to show what the program draws.
//
// Return:
//   Number of frames
inline u8 LightGun_GetFrameLatency() { return g_LightGun_Latency; }

#if (LIGHTGUN_USE_CALIBRATE)
// Function: LightGun_Phenix_Calibrate
// Measure the latency of the display: the screen gets black, the player aims
// at it and presses the trigger A, then the screen gets white.
// The callback is called with LIGHTGUN_EVENT_CALIB_BLACK, LIGHTGUN_EVENT_CALIB_WHITE,
// then LIGHTGUN_EVENT_GAME. The interrupts must be enabled.
//
// Return:
//   FALSE if the light was seen on the black screen, or not seen on the white
//   one: the latency is not changed
bool LightGun_Phenix_Calibrate();
#endif

#endif // (LIGHTGUN_USE_UPDATE)

#endif // (LIGHTGUN_DRIVER & LIGHTGUN_PHENIX)

//-----------------------------------------------------------------------------
// The names of MSXgl 1.5.3
//-----------------------------------------------------------------------------

#if (LIGHTGUN_DRIVER & LIGHTGUN_PHENIX)

#define LGun_EventCB				LightGun_EventCB

#define LGUN_STATE_DEFAULT			LIGHTGUN_STATE_IDLE
#define LGUN_STATE_DETECT			LIGHTGUN_STATE_DETECT
#define LGUN_STATE_BLACK			LIGHTGUN_STATE_BLACK
#define LGUN_STATE_WHITE			LIGHTGUN_STATE_WHITE
#define LGUN_STATE_HIT				LIGHTGUN_STATE_HIT
#define LGUN_STATE_MAX				LIGHTGUN_STATE_MAX

#define LGUN_EVENT_REF1				LIGHTGUN_EVENT_REF1
#define LGUN_EVENT_DETECT			LIGHTGUN_EVENT_DETECT
#define LGUN_EVENT_REF2				LIGHTGUN_EVENT_REF2
#define LGUN_EVENT_GAME				LIGHTGUN_EVENT_GAME
#define LGUN_EVENT_HIT				LIGHTGUN_EVENT_HIT
#define LGUN_EVENT_MAX				LIGHTGUN_EVENT_MAX

#define Lightgun_Phenix_GetRaw		LightGun_Phenix_GetRaw
#define Lightgun_Phenix_GetCounter	LightGun_Phenix_GetCounter
#define Lightgun_Phenix_GetState	LightGun_Phenix_GetState

#endif // (LIGHTGUN_DRIVER & LIGHTGUN_PHENIX)
