// Tests of the light gun and V9990 modules. The V9990 is tested when there is
// one (openMSX: -ext gfx9000). The gun, its trigger and a display with a
// latency are simulated: the module is compiled here with the functions that
// read them.
#include "msxgl.h"
#include "v9990.h"
#include "../test.h"
#include "input.h"
#include "system.h"

#define SCREEN_BLACK				0
#define SCREEN_TARGET				1 // White square on the target
#define SCREEN_GAME					2
#define SCREEN_WHITE				3

#define LATENCY_MAX					80

//=============================================================================
// SIMULATION
//=============================================================================

u8   g_Screen;					// What the program draws
u8   g_History[LATENCY_MAX];	// What it drew in the last frames
u8   g_Now;
u8   g_Delay;					// Latency of the display, in frames
u8   g_Aim;						// Light seen when the target is shown
u8   g_GameLight;				// Light seen on the game screen
u8   g_BlackLight;				// Light seen on the black screen
u16  g_Time;					// Frames since the start
u16  g_Press, g_Release;		// Frames with the trigger pressed
u8   g_Port;

// Next frame: the display shows what was drawn some frames ago
void NextFrame()
{
	g_Time++;
	if (++g_Now == LATENCY_MAX)
		g_Now = 0;
	g_History[g_Now] = g_Screen;
}

u8 ReadGun(u8 port)
{
	u8 pos = g_Now >= g_Delay ? g_Now - g_Delay : g_Now + LATENCY_MAX - g_Delay;
	u8 light = g_BlackLight;
	switch (g_History[pos])
	{
	case SCREEN_TARGET: light = g_Aim; break;
	case SCREEN_WHITE:  light = g_Aim; break;
	case SCREEN_GAME:   light = g_GameLight; break;
	}
	g_Port = port;
	// The trigger A is 0 when pressed; the trigger B is released, bits 6 and 7 are noise
	bool trig = (g_Time >= g_Press) && (g_Time < g_Release);
	return light | (trig ? 0xE0 : 0xF0);
}

#define Joystick_Read(port)			ReadGun(port)
#define Halt()						NextFrame()
#include "../../../engine/src/device/lightgun.c"
#include "../../../engine/src/device/lightgun_calib.c"
#undef Halt

//=============================================================================
// TOOLS
//=============================================================================

u8  g_Events[12];
u16 g_EventTime[12];
u8  g_EventNum;

void Event(u8 event)
{
	if (g_EventNum < numberof(g_Events))
	{
		g_Events[g_EventNum] = event;
		g_EventTime[g_EventNum++] = g_Time;
	}
	switch (event)
	{
	case LIGHTGUN_EVENT_REF1:
	case LIGHTGUN_EVENT_REF2:
	case LIGHTGUN_EVENT_CALIB_BLACK: g_Screen = SCREEN_BLACK; break;
	case LIGHTGUN_EVENT_DETECT:      g_Screen = SCREEN_TARGET; break;
	case LIGHTGUN_EVENT_CALIB_WHITE: g_Screen = SCREEN_WHITE; break;
	case LIGHTGUN_EVENT_GAME:        g_Screen = SCREEN_GAME; break;
	}
}

void Start(u8 delay, u8 aim, u8 game, u8 black)
{
	g_Delay = delay;
	g_Aim = aim;
	g_GameLight = game;
	g_BlackLight = black;
	g_Screen = SCREEN_GAME;
	for (u8 i = 0; i < LATENCY_MAX; ++i)
		g_History[i] = SCREEN_GAME;
	g_Time = 0;
	g_Press = 5;
	g_Release = 10;
	g_EventNum = 0;
	g_LightGun_TrigPrev = FALSE;
	g_LightGun_State = LIGHTGUN_STATE_IDLE;
	LightGun_SetFrameDuration(2);
	LightGun_SetFrameLatency(4);
	LightGun_Phenix_Init(Event, JOY_PORT_2);
}

void Run(u8 frames)
{
	while (frames--)
	{
		NextFrame();
		LightGun_Phenix_Update();
	}
}

u8 Count(u8 event)
{
	u8 num = 0;
	for (u8 i = 0; i < g_EventNum; ++i)
		if (g_Events[i] == event)
			num++;
	return num;
}

u16 TimeOf(u8 event)
{
	for (u8 i = 0; i < g_EventNum; ++i)
		if (g_Events[i] == event)
			return g_EventTime[i];
	return 0;
}

//=============================================================================
// TESTS
//=============================================================================

// The functions of a value
u8 Test_Read()
{
	CHECK(1, LightGun_ASCII_GetTrigger(0x1F) && !LightGun_ASCII_GetTrigger(0x3F));
	CHECK(2, LightGun_ASCII_GetLight(0x3F) && !LightGun_ASCII_GetLight(0x2F));
	CHECK(3, LightGun_GunStick_GetTrigger(0x2F) && !LightGun_GunStick_GetTrigger(0x3F));
	CHECK(4, LightGun_GunStick_GetLight(0x3D) && !LightGun_GunStick_GetLight(0x3F));
	// The light of the Phenix gun does not depend on its triggers
	Start(0, 15, 7, 0);
	Run(1);
	CHECK(5, g_Port == JOY_PORT_2);
	CHECK(6, LightGun_Phenix_GetRaw() == 0x37);
	CHECK(7, LightGun_Phenix_GetLightValue() == 7 && !LightGun_Phenix_GetLight());
	CHECK(8, !LightGun_Phenix_GetTriggerA() && !LightGun_Phenix_GetTriggerB());
	g_GameLight = 8;
	Run(1);
	CHECK(9, LightGun_Phenix_GetLightValue() == 8 && LightGun_Phenix_GetLight());
	return 0;
}

// A hit, with displays of any latency up to the one allowed
u8 Test_Hit()
{
	for (u8 delay = 0; delay <= 4; ++delay)
	{
		for (u8 game = 0; game < 16; game += 15)
		{
			Start(delay, 12, game, 2);
			Run(40);
			CHECK(1, Count(LIGHTGUN_EVENT_HIT) == 1);
			CHECK(2, Count(LIGHTGUN_EVENT_REF1) == 1 && Count(LIGHTGUN_EVENT_DETECT) == 1);
			CHECK(3, Count(LIGHTGUN_EVENT_REF2) == 1 && Count(LIGHTGUN_EVENT_GAME) == 1);
			CHECK(4, g_Screen == SCREEN_GAME && LightGun_Phenix_GetState() == LIGHTGUN_STATE_IDLE);
		}
	}
	return 0;
}

// The gun aims elsewhere: it sees the same dark or light everywhere
u8 Test_Miss()
{
	for (u8 light = 0; light < 16; light += 15)
	{
		Start(1, light, light, light);
		Run(40);
		CHECK(1, Count(LIGHTGUN_EVENT_HIT) == 0);
		CHECK(2, Count(LIGHTGUN_EVENT_GAME) == 1);
		CHECK(3, g_Screen == SCREEN_GAME && LightGun_Phenix_GetState() == LIGHTGUN_STATE_IDLE);
	}
	// The trigger held is one shot, and the next one is another
	Start(1, 15, 0, 0);
	g_Release = 40;
	Run(60);
	CHECK(4, Count(LIGHTGUN_EVENT_REF1) == 1 && Count(LIGHTGUN_EVENT_HIT) == 1);
	g_Press = g_Time + 3;
	g_Release = g_Press + 3;
	Run(40);
	CHECK(5, Count(LIGHTGUN_EVENT_REF1) == 2 && Count(LIGHTGUN_EVENT_HIT) == 2);
	return 0;
}

// The duration of the phases
u8 Test_Duration()
{
	for (u8 frames = 1; frames <= 6; ++frames)
	{
		Start(1, 15, 0, 0);
		LightGun_SetFrameDuration(frames);
		CHECK(1, LightGun_GetFrameDuration() == frames);
		Run(60);
		u16 time = TimeOf(LIGHTGUN_EVENT_REF1);
		CHECK(2, time == g_Press);
		CHECK(3, TimeOf(LIGHTGUN_EVENT_DETECT) == time + frames);
		CHECK(4, TimeOf(LIGHTGUN_EVENT_REF2) == time + 2 * frames);
		CHECK(5, Count(LIGHTGUN_EVENT_HIT) == 1);
	}
	return 0;
}

// A display slower than the latency allowed does not hit, until calibrated
u8 Test_Calibrate()
{
	Start(12, 15, 0, 0);
	LightGun_SetFrameLatency(1);
	Run(60);
	CHECK(1, Count(LIGHTGUN_EVENT_HIT) == 0);
	for (u8 delay = 0; delay <= 40; delay += 8)
	{
		Start(delay, 15, 0, 0);
		g_Press = 70; // The time to aim, longer than the latency
		g_Release = 200;
		CHECK(2, LightGun_Phenix_Calibrate());
		CHECK(3, LightGun_GetFrameLatency() == delay + 1);
		CHECK(4, g_EventNum == 3 && g_Events[0] == LIGHTGUN_EVENT_CALIB_BLACK);
		CHECK(5, g_Events[1] == LIGHTGUN_EVENT_CALIB_WHITE && g_Events[2] == LIGHTGUN_EVENT_GAME);
		// The trigger is still pressed: no detection
		Run(60);
		CHECK(6, g_EventNum == 3);
		// Then a shot
		g_Press = 220;
		g_Release = 225;
		Run(200);
		CHECK(7, Count(LIGHTGUN_EVENT_HIT) == 1);
	}
	return 0;
}

// A calibration that fails keeps the latency
u8 Test_NoCalib()
{
	Start(2, 0, 0, 0); // No light at all
	g_Press = 20;
	g_Release = 25;
	LightGun_SetFrameLatency(7);
	CHECK(1, !LightGun_Phenix_Calibrate());
	CHECK(2, LightGun_GetFrameLatency() == 7);
	CHECK(3, g_Events[2] == LIGHTGUN_EVENT_GAME && g_Time < 100);
	Start(2, 15, 15, 15); // Light on the black screen
	g_Press = 20;
	g_Release = 25;
	LightGun_SetFrameLatency(7);
	CHECK(4, !LightGun_Phenix_Calibrate());
	CHECK(5, LightGun_GetFrameLatency() == 7);
	CHECK(6, g_EventNum == 2 && g_Events[1] == LIGHTGUN_EVENT_GAME);
	return 0;
}

// The addresses of the V9990 have 19 bits: a different value at each one, all
// written before they are read
const u32 g_V9Address[] = { 0x00000, 0x00001, 0x00100, 0x01234, 0x04000, 0x10000, 0x12345, 0x40000, 0x41234, 0x7BFFF, 0x7FDFF };

u8 Test_V9990()
{
	if (!V9_Detect())
		return SKIPPED;
	for (u8 i = 0; i < numberof(g_V9Address); ++i)
		V9_Poke(g_V9Address[i], 0x30 + i);
	for (u8 i = 0; i < numberof(g_V9Address); ++i)
		CHECK(1 + i, V9_Peek(g_V9Address[i]) == 0x30 + i);
	// A block across 64 KB
	for (u16 i = 0; i < 512; ++i)
		g_Buffer[i] = (u8)(i * 7) ^ (i >> 8);
	V9_WriteVRAM(0x1FF00, g_Buffer, 512);
	Mem_Set(0, g_Buffer, 512);
	V9_ReadVRAM(0x1FF00, g_Buffer, 512);
	for (u16 i = 0; i < 512; ++i)
		CHECK(20, g_Buffer[i] == (u8)((u8)(i * 7) ^ (i >> 8)));
	CHECK(21, V9_Peek(0x20000) == (u8)((u8)(256 * 7) ^ 1));
	return 0;
}

const Test g_Tests[] =
{
	{ "LG read",      Test_Read },
	{ "LG hit",       Test_Hit },
	{ "LG miss",      Test_Miss },
	{ "LG duration",  Test_Duration },
	{ "LG calibrate", Test_Calibrate },
	{ "LG no calib",  Test_NoCalib },
	{ "V9990",        Test_V9990 },
};

void main()
{
	RunTests("MSXgl device tests", g_Tests, numberof(g_Tests));
}
