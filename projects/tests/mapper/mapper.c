// Test of the 16-bit mappers. The segment 20 begins with 'L', the 276 with 'H'
#include "msxgl.h"
#include "rom_mapper.h"
#include "font/font_mgl_sample6.h" // The BIOS, with its font, is not visible with the NEO-8 and NEO-16

// The bank at 0x8000, the one of set_bank
#if (ROM_MAPPER == ROM_NEO8)
	#define TEST_BANK				4
	#define FIRST_BANK				2 // The bank at 0x4000, with the segment 0
#elif (ROM_MAPPER == ROM_NEO16)
	#define TEST_BANK				2
	#define FIRST_BANK				1
#elif (ROM_MAPPER == ROM_ASCII16X)
	#define TEST_BANK				1
	#define FIRST_BANK				0
#else // ROM_YAMANOOTO, ROM_POPOLON
	#define TEST_BANK				2
	#define FIRST_BANK				0
#endif

// The NEO-8 and NEO-16 ROMs have their own ISR, which calls it
void VDP_InterruptHandler() {}

// The routines of BANKEDCALL
void SetBank(u8 seg) { __asm__ volatile("call set_bank" : : "a"(seg)); }
__NAKED u8 GetBank()
{
	__asm
		call get_bank
		ld l,a
		ld h,0
		ret
	__endasm;
}

u8 g_Line;
u8 g_Failed;

void Result(const c8* name, bool ok)
{
	Print_DrawTextAt(0, g_Line, name);
	Print_DrawTextAt(24, g_Line++, ok ? "OK" : "FAIL");
	if (!ok)
		g_Failed++;
}

#define FirstByte()					(*(volatile u8*)0x8000)

void main()
{
	// Before anything changes the banks
	u16 first = GET_BANK_SEGMENT(FIRST_BANK);
	u16 last = GET_BANK_SEGMENT(TEST_BANK);

	VDP_SetMode(VDP_MODE_SCREEN0);
	VDP_ClearVRAM();
	Print_SetTextFont(g_Font_MGL_Sample6, 0);
	Print_DrawTextAt(0, 0, "MSXgl 16-bit mapper test");
	g_Line = 2;
	g_Failed = 0;

	Result("first segment at boot", first == 0);
	Result("tested segment at boot", last == TEST_BANK - FIRST_BANK);

	SET_BANK_SEGMENT(TEST_BANK, 20);
	Result("segment 20", FirstByte() == 'L');
	SET_BANK_SEGMENT(TEST_BANK, 276);
	Result("segment 276", FirstByte() == 'H');
	Result("its number", GET_BANK_SEGMENT(TEST_BANK) == 276);

	SetBank(20);
	Result("set_bank from 276", FirstByte() == 'L');
	Result("its number", GET_BANK_SEGMENT(TEST_BANK) == 20);
	Result("get_bank", GetBank() == 20);

	Print_SetPosition(0, 22);
	Print_DrawText(g_Failed ? "FAILED" : "ALL PASSED");
	while (1)
		Halt();
}
