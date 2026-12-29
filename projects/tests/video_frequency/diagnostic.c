// Runtime diagnostic for VIDEO_FREQ. The screen is intentionally plain text
// so fMSX can capture it with -dumpscreen as part of an automated test.
#include "msxgl.h"

volatile u16 g_VBlankCount;
volatile u16 g_Seconds;
volatile u16 g_MotionPosition;
u16 g_MotionAccumulator;
u8 g_EffectiveFrequency;

void VBlankHook()
{
	g_VBlankCount++;
	g_MotionAccumulator += 60;
	while (g_MotionAccumulator >= g_EffectiveFrequency)
	{
		g_MotionAccumulator -= g_EffectiveFrequency;
		g_MotionPosition++;
	}
	if ((g_VBlankCount % g_EffectiveFrequency) == 0)
		g_Seconds++;
}

static const c8* PolicyName()
{
	switch (g_VideoFrequencyConfig)
	{
	case VIDEO_FREQ_50HZ: return "50HZ";
	case VIDEO_FREQ_60HZ: return "60HZ";
	default:              return "AUTO";
	}
}

void main()
{
	// This must be sampled before VDP_SetMode(), because AUTO deliberately
	// keeps the machine/BIOS cadence.
	u8 biosFrequency = (Sys_GetBIOSInfo() & SYS_FREQ_50HZ) ? 50 : 60;

	VDP_SetMode(VDP_MODE_SCREEN0);
	VDP_ClearVRAM();
	Print_SetTextFont(PRINT_DEFAULT_FONT, 1);

	g_EffectiveFrequency = Sys_Is50Hz() ? 50 : 60;
	g_VBlankCount = 0;
	g_Seconds = 0;
	g_MotionPosition = 0;
	g_MotionAccumulator = 0;

	Print_DrawTextAt(0, 0, "MSXgl VIDEO_FREQ diagnostic");
	Print_DrawTextAt(0, 2, "policy:");
	Print_DrawTextAt(9, 2, PolicyName());
	Print_DrawTextAt(0, 3, "BIOS Hz:");
	Print_DrawIntAt(9, 3, biosFrequency);
	Print_DrawTextAt(0, 4, "effective Hz:");
	Print_DrawIntAt(14, 4, g_EffectiveFrequency);
	Print_DrawTextAt(0, 5, "R#9 NT:");
	Print_DrawIntAt(9, 5, VDP_GetFrequency() ? 1 : 0);
	Print_DrawTextAt(0, 7, "VBlanks:");
	Print_DrawTextAt(0, 8, "seconds:");
	Print_DrawTextAt(0, 9, "motion (60 units/s):");
	BIOS_SetHookCallback(H_TIMI, VBlankHook);

	while (1)
	{
		Halt();
		Print_DrawIntAt(10, 7, g_VBlankCount);
		Print_DrawIntAt(10, 8, g_Seconds);
		Print_DrawIntAt(21, 9, g_MotionPosition);
	}
}
