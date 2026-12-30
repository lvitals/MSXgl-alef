// Tests of the JSX and JSX-C controllers, simulated by jsx.tcl (openMSX)
#include "msxgl.h"
#include "device/jsx.h"
#include "../test.h"

// The simulator takes the ID of its device from this port. Bit 7: JSX-C
#define SIMULATOR_PORT				0x2E
#define SIMULATOR_JSXC				0x80

// The k-th byte of the device (jsx.tcl has the same formula)
#define DATA(id, k)					(((k) * 7 + (id)) & 0x3F)

#define EMPTY						0xEE

// 0 byte, 1 row, 1 axis, 2 axes and 1 row, 3 axes and 3 rows, 15 axes and 3 rows
const u8 g_IDs[] = { 0x00, 0x01, 0x04, 0x09, 0x0F, 0x3F };
const u8 g_Ports[] = { INPUT_PORT1, INPUT_PORT2 };

u8 g_Data[300];

// Connect a device. The pin 8 LOW for more than 1 ms resets the counter of JSX-C
void Connect(u8 id)
{
	Port_Write(P_PSG_REGS, 15);
	Port_Write(P_PSG_DATA, 0);
	Port_Write(SIMULATOR_PORT, id);
	for (volatile u8 i = 0; i < 200; ++i) {}
}

u8 TestDetect(u8 type)
{
	for (u8 p = 0; p < numberof(g_Ports); ++p)
		for (u8 i = 0; i < numberof(g_IDs); ++i)
		{
			Connect(g_IDs[i] | type);
			DisableInterrupt(); // The BIOS reads the joysticks
			u8 id = type ? JSXC_Detect(g_Ports[p]) : JSX_Detect(g_Ports[p]);
			EnableInterrupt();
			CHECK(1 + i + p * 10, id == g_IDs[i]);
		}
	return 0;
}

u8 TestRead(u8 type)
{
	for (u8 p = 0; p < numberof(g_Ports); ++p)
		for (u8 i = 0; i < numberof(g_IDs); ++i)
		{
			u8 size = JSX_GetAxisNumber(g_IDs[i]) + JSX_GetRowsNumber(g_IDs[i]);
			Connect(g_IDs[i] | type);
			loop (n, 2) // The second time, the device begins again
			{
				Mem_Set(EMPTY, g_Data, sizeof(g_Data));
				DisableInterrupt();
				u8 id = type ? JSXC_Read(g_Ports[p], g_Data) : JSX_Read(g_Ports[p], g_Data);
				EnableInterrupt();
				CHECK(1 + i + p * 10, id == g_IDs[i]);
				for (u8 k = 0; k < size; ++k)
					CHECK(41 + i + p * 10, g_Data[k] == DATA(g_IDs[i], k + 1));
				for (u16 k = size; k < sizeof(g_Data); ++k)
					CHECK(81 + i + p * 10, g_Data[k] == EMPTY);
			}
		}
	return 0;
}

bool HasSimulator()
{
	Connect(0x09);
	loop (i, 2) // The breakpoints of the simulator work from the next interrupt
		Halt();
	DisableInterrupt();
	u8 id = JSX_Detect(INPUT_PORT1);
	EnableInterrupt();
	return id == 0x09;
}

u8 Test_Detect()     { return HasSimulator() ? TestDetect(0) : SKIPPED; }
u8 Test_Read()       { return HasSimulator() ? TestRead(0) : SKIPPED; }
u8 Test_DetectJSXC() { return HasSimulator() ? TestDetect(SIMULATOR_JSXC) : SKIPPED; }
u8 Test_ReadJSXC()   { return HasSimulator() ? TestRead(SIMULATOR_JSXC) : SKIPPED; }

const Test g_Tests[] =
{
	{ "JSX detect",   Test_Detect },
	{ "JSX read",     Test_Read },
	{ "JSX-C detect", Test_DetectJSXC },
	{ "JSX-C read",   Test_ReadJSXC },
};

void main()
{
	RunTests("MSXgl JSX tests", g_Tests, numberof(g_Tests));
}
