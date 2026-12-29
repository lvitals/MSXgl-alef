// Test of a user library
#include "msxgl.h"
#include "../test.h"
#include "lib/boxes.h"

u8 Test_Variable()
{
	CHECK(1, g_BoxNum == 1000);
	return 0;
}

u8 Test_Assembly()
{
	CHECK(1, Box_Sum(0x12FF, 0x0102) == 0x1401);
	return 0;
}

// The library calls the engine modules of the program
u8 Test_Engine()
{
	VDP_SetMode(VDP_MODE_SCREEN1);
	VDP_FillVRAM_16K(0, g_ScreenLayoutLow, 32 * 24);
	Print_SetTextFont(PRINT_DEFAULT_FONT, 1);
	Box_Draw(4, 3, 5, 2, 'X');
	CHECK(1, g_BoxNum == 1001);
	u8 chr = VDP_Peek_16K(g_ScreenLayoutLow + 3 * 32 + 4);
	CHECK(2, chr != 0);
	CHECK(3, IsVRAMFilled(g_ScreenLayoutLow + 3 * 32 + 4, 0, 5, chr));
	CHECK(4, IsVRAMFilled(g_ScreenLayoutLow + 4 * 32 + 4, 0, 5, chr));
	CHECK(5, IsVRAMFilled(g_ScreenLayoutLow + 5 * 32, 0, 32, 0));
	return 0;
}

const Test g_Tests[] =
{
	{ "Variable", Test_Variable },
	{ "Assembly", Test_Assembly },
	{ "Engine",   Test_Engine },
};

void main()
{
	RunTests("MSXgl library test", g_Tests, numberof(g_Tests));
}
