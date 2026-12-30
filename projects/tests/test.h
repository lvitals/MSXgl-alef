// Common part of the test programs: the checks, some tools and the display of
// the results. Included once, by the source of the program.
#pragma once

#define SKIPPED						0xFF
#define CHECK(num, cond)			if (!(cond)) return (num)

// A test returns 0, or the number of its first check that failed
typedef struct Test
{
	const c8* Name;
	u8 (*Function)();
} Test;

#define TEST_MAX					40 // Two columns of 20 lines

u8 g_Results[TEST_MAX];
u8 g_Buffer[600];

// Tell if a VRAM area has the same value everywhere
bool IsVRAMFilled(u16 addr, u8 high, u16 size, u8 val)
{
	while (size)
	{
		u16 len = size > 256 ? 256 : size;
		VDP_ReadVRAM(addr, high, g_Buffer, len);
		for (u16 i = 0; i < len; ++i)
			if (g_Buffer[i] != val)
				return FALSE;
		addr += len;
		if (addr < len)
			high++;
		size -= len;
	}
	return TRUE;
}

// Characters drawn after PRINT_DATA.DrawChar = CaptureChar
c8 g_Text[16];
u8 g_TextLen;

void CaptureChar(u8 chr)
{
	if (g_TextLen < sizeof(g_Text) - 1)
		g_Text[g_TextLen++] = chr;
}

// Run the tests, then show their results
void RunTests(const c8* title, const Test* tests, u8 num)
{
	for (u8 i = 0; i < num; ++i)
		g_Results[i] = tests[i].Function();

	#ifdef TESTS_DONE // What the tests leave and the results need back
	TESTS_DONE();
	#endif

	// The results, in two columns
	VDP_SetMode(VDP_MODE_SCREEN0);
	VDP_ClearVRAM();
	Print_SetTextFont(PRINT_DEFAULT_FONT, 1);
	Print_DrawTextAt(0, 0, title);
	u8 failed = 0;
	for (u8 i = 0; i < num; ++i)
	{
		u8 x = (i & 1) ? 20 : 0;
		u8 y = 2 + i / 2;
		u8 res = g_Results[i];
		Print_DrawTextAt(x, y, tests[i].Name);
		Print_SetPosition(x + 13, y);
		if (res == 0)
			Print_DrawText("OK");
		else if (res == SKIPPED)
			Print_DrawText("SKIP");
		else
		{
			Print_DrawText("FAIL");
			Print_DrawInt(res);
			failed++;
		}
	}
	Print_SetPosition(0, 22);
	if (failed)
	{
		Print_DrawInt(failed);
		Print_DrawText(" FAILED");
	}
	else
		Print_DrawText("ALL PASSED");
	while (1)
		Halt();
}
