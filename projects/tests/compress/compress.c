// Tests of the unpackers. Each test returns 0, or the number of its first
// check that failed: 1 is the RAM, then one check for each address in VRAM.
#include "msxgl.h"
#include "../test.h"
#if (TEST_PLE)
#include "compress/pletter.h"
#elif (TEST_BIT)
#include "compress/bitbuster.h"
#include "compress/bitbuster2.h"
#elif (TEST_LZ)
#include "compress/lz48.h"
#include "compress/zx0.h"
#elif (TEST_BITS)
#include "compress/rleb.h"
#else
#include "compress.h"
#include "compress/rle0.h"
#include "compress/rle4.h"
#include "compress/rle8.h"
#endif

#define EMPTY						0x5A // Value of the VRAM around the data

#if (TEST_PLE || TEST_BIT || TEST_LZ)
	#define DATA_SIZE				8192
#else
	#define DATA_SIZE				3001
#endif

typedef void (*ToRAM)(const void* source, void* dest);
typedef void (*ToVRAM)(const void* source, u16 low, u8 high);

//=============================================================================
// DATA
//=============================================================================

#if (TEST_PLE || TEST_BIT || TEST_LZ)
INCLUDE_BIN(g_Data,        "../../samples/content/zip/data10.bin");
#else
INCLUDE_BIN(g_Data,        "runs.bin");
#endif

// The data packed by the Makefile, in the folder of the variant
#include "asm.h"
#define INCLUDE_PACKED(label, file)	__asm__(".section .rodata\n.globl " #label "\n" #label ":\n\t.incbin \"" ASM_STR(DATA_DIR) "/" file "\"\n.text\n"); \
									extern const u8 label[]
#if (TEST_MSXZIP && TEST_PLE)
INCLUDE_PACKED(g_Pletter,  "data.pletter");
#elif (TEST_MSXZIP && TEST_BIT)
INCLUDE_PACKED(g_Bitbuster, "data.bitbuster");
INCLUDE_PACKED(g_Bitbuster2, "data.bitbuster2");
#elif (TEST_MSXZIP && TEST_LZ)
INCLUDE_PACKED(g_LZ48,     "data.lz48");
INCLUDE_PACKED(g_ZX0,      "data.zx0");
#elif (TEST_PLE)
INCLUDE_BIN(g_Pletter,     "../../samples/content/zip/data10.pl5");
#elif (TEST_BIT)
INCLUDE_BIN(g_Bitbuster,   "../../samples/content/zip/data10.pck");
INCLUDE_BIN(g_Bitbuster2,  "../../samples/content/zip/data10.bb2");
#elif (TEST_LZ)
INCLUDE_BIN(g_LZ48,        "../../samples/content/zip/data10.z48");
INCLUDE_BIN(g_ZX0,         "../../samples/content/zip/data10.zx0");
#elif (TEST_BITS)
INCLUDE_PACKED(g_RLEb,     "runs.rlb");
#else
INCLUDE_PACKED(g_RLE0,     "runs.rl0");
INCLUDE_PACKED(g_RLE4,     "runs.rl4");
INCLUDE_PACKED(g_RLE8,     "runs.rl8");
INCLUDE_PACKED(g_RLEp,     "runs.rlep");
#endif
#if (TEST_BIT)
// The end of the data above
__asm__(".section .rodata\n.globl g_DataEnd\ng_DataEnd:\n.text\n");
extern const u8 g_DataEnd[];
#endif

u8 g_RAM[DATA_SIZE + 1];

//=============================================================================
// TOOLS
//=============================================================================

// VRAM in pages of 256 bytes, so an access never goes to another 16 KB
#if (UNPACK_VRAM_128K)
	#define PAGE_NUM				512
	#define ReadPage(page)			VDP_ReadVRAM((page) << 8, (page) >> 8, g_Buffer, 256)
	#define FillPage(page)			VDP_FillVRAM(EMPTY, (page) << 8, (page) >> 8, 256)
#else
	#define PAGE_NUM				64
	#define ReadPage(page)			VDP_ReadVRAM_16K((page) << 8, g_Buffer, 256)
	#define FillPage(page)			VDP_FillVRAM_16K(EMPTY, (page) << 8, 256)
#endif

__NAKED bool IsEmpty(const u8* ptr, u16 size)
{
	__asm
		ld hl,4
		add hl,sp
		ld c,(hl)
		inc hl
		ld b,(hl)	// size
		dec hl
		dec hl
		ld a,(hl)
		dec hl
		ld l,(hl)
		ld h,a	// ptr
		ld a,b
		or c
		jr z,empty_yes
		ld a,EMPTY
	empty_loop:
		cpi
		jr nz,empty_no
		jp pe,empty_loop
	empty_yes:
		ld hl,1
		ret
	empty_no:
		ld hl,0
		ret
	__endasm;
}

bool IsSame(const u8* ptr, const u8* ref, u16 size)
{
	while (size--)
		if (*ptr++ != *ref++)
			return FALSE;
	return TRUE;
}

// Tell if the VRAM has the data at an address (num times), and nothing around:
// in the whole VRAM, or in the nearest pages
bool IsUnpacked(u16 low, u8 high, u8 num, bool all)
{
	u16 first = (high << 8) + (low >> 8);
	u16 pos = 0;
	u16 total = num * DATA_SIZE;
	u16 last = first + (((low & 0xFF) + total - 1) >> 8);
	u16 from = (all || first == 0) ? 0 : first - 1;
	u16 to = (all || last == PAGE_NUM - 1) ? PAGE_NUM : last + 2;
	for (u16 page = from; page < to; ++page)
	{
		ReadPage(page);
		if ((page < first) || (page > last))
		{
			if (!IsEmpty(g_Buffer, 256))
				return FALSE;
			continue;
		}
		u16 start = (page == first) ? low & 0xFF : 0;
		u16 end = (page == last) ? ((low + total - 1) & 0xFF) + 1 : 256;
		if (!IsEmpty(g_Buffer, start) || !IsEmpty(g_Buffer + end, 256 - end))
			return FALSE;
		// The data may start again in the page
		for (u16 i = start; i < end; ++i)
		{
			if (g_Buffer[i] != g_Data[pos])
				return FALSE;
			if (++pos == DATA_SIZE)
				pos = 0;
		}
	}
	return TRUE;
}

void ClearAll()
{
	for (u16 page = 0; page < PAGE_NUM; ++page)
		FillPage(page);
}

bool TryAll(ToVRAM unpack, const void* source, u16 low, u8 high)
{
	ClearAll();
	unpack(source, low, high);
	return IsUnpacked(low, high, 1, TRUE);
}

// The same around an address at all the positions of a boundary
bool TryAround(ToVRAM unpack, const void* source, u16 low, u8 high, u8 num, u8 step)
{
	ClearAll();
	for (; num; --num, low += step)
	{
		unpack(source, low, high);
		if (!IsUnpacked(low, high, 1, FALSE))
			return FALSE;
		u16 page = (high << 8) + (low >> 8);
		for (u8 i = 0; i <= DATA_SIZE / 256 + 1; ++i)
			if (page + i < PAGE_NUM)
				FillPage(page + i);
	}
	return TRUE;
}

u8 TestAll(ToRAM toRAM, ToVRAM toVRAM, const void* source)
{
	VDP_SetMode(VDP_MODE_SCREEN1);
	g_RAM[DATA_SIZE] = EMPTY;
	toRAM(source, g_RAM);
	CHECK(1, IsSame(g_RAM, g_Data, DATA_SIZE) && (g_RAM[DATA_SIZE] == EMPTY));
	CHECK(2, TryAll(toVRAM, source, 0x0000, 0));
	CHECK(3, TryAll(toVRAM, source, 0x1234, 0));
	CHECK(4, TryAll(toVRAM, source, 0x4000 - DATA_SIZE, 0)); // Up to the end
#if (UNPACK_VRAM_128K)
	// The address does not go to the next 16 KB by itself in this mode
	CHECK(5, TryAll(toVRAM, source, 0x3A00, 0));
	CHECK(6, TryAll(toVRAM, source, 0xFA00, 0));
	// These modes do it
	VDP_SetMode(VDP_MODE_SCREEN5);
	CHECK(7, TryAll(toVRAM, source, 0x3A00, 0));
	CHECK(8, TryAll(toVRAM, source, 0xFA00, 0));
	CHECK(9, TryAll(toVRAM, source, 0x0000, 1));
	CHECK(10, TryAll(toVRAM, source, (u16)(0x10000 - DATA_SIZE), 1)); // Up to the end
	CHECK(11, TryAround(toVRAM, source, 0x7E01, 0, 12, 23));
	CHECK(12, TryAround(toVRAM, source, 0xF901, 0, 12, 23));
	VDP_SetMode(VDP_MODE_SCREEN8);
	CHECK(13, TryAll(toVRAM, source, 0xFA00, 0));
	CHECK(14, TryAll(toVRAM, source, 0x3A00, 1));
	CHECK(15, TryAll(toVRAM, source, 0x4000 - DATA_SIZE, 0));
#endif
	return 0;
}

// The functions with the parameters of COMPRESS_VRAM_ADDR
#if (UNPACK_VRAM_128K)
	#define TO_VRAM(name) void name##_Test(const void* source, u16 low, u8 high) { name##_UnpackToVRAM(source, low, high); }
#else
	#define TO_VRAM(name) void name##_Test(const void* source, u16 low, u8 high) { high; name##_UnpackToVRAM(source, low); }
#endif
#define TEST(name)					TO_VRAM(name) u8 Test_##name() { return TestAll(name##_UnpackToRAM, name##_Test, g_##name); }

//=============================================================================
// TESTS
//=============================================================================

// The function for the first 16 KB, that all the machines have
#define TRY_16K(num, name) \
	ClearAll(); \
	name##_UnpackToVRAM_16K(g_##name, 0x1234); \
	CHECK(num, IsUnpacked(0x1234, 0, 1, TRUE))

#if (TEST_PLE)
TEST(Pletter)

u8 Test_16K()
{
	VDP_SetMode(VDP_MODE_SCREEN1);
	TRY_16K(1, Pletter);
	return 0;
}
#elif (TEST_BIT)
TEST(Bitbuster)
TEST(Bitbuster2)

u8 Test_16K()
{
	VDP_SetMode(VDP_MODE_SCREEN1);
	TRY_16K(1, Bitbuster);
	TRY_16K(2, Bitbuster2);
	return 0;
}

// Bitbuster 2 data of two blocks: the same one twice
#define BB2_SIZE					(u16)(g_DataEnd - g_Bitbuster2)

u8 Test_Blocks()
{
	VDP_SetMode(VDP_MODE_SCREEN1);
	g_RAM[0] = 2;
	Mem_Copy(g_Bitbuster2 + 1, g_RAM + 1, BB2_SIZE - 1);
	Mem_Copy(g_Bitbuster2 + 1, g_RAM + BB2_SIZE, BB2_SIZE - 1);
	ClearAll();
	Bitbuster2_UnpackToVRAM_16K(g_RAM, 0);
	CHECK(1, IsUnpacked(0, 0, 2, TRUE));
	return 0;
}
#elif (TEST_LZ)
TEST(LZ48)
TEST(ZX0)

u8 Test_16K()
{
	VDP_SetMode(VDP_MODE_SCREEN1);
	TRY_16K(1, LZ48);
	TRY_16K(2, ZX0);
	return 0;
}
#elif (TEST_BITS)
TEST(RLEb)

// Runs of bits given by hand: long ones, empty ones and an end inside a run
u8 Test_Bits()
{
	static const u8 packed[] = { 0, 4, 8, 1, 3, 255, 0, 10, 7, 0, 0 };
	static const u8 data[] = { 0xF0, 0x08 };
	Mem_Set(EMPTY, g_RAM, 64);
	RLEb_UnpackToRAM(packed, g_RAM);
	CHECK(1, IsSame(g_RAM, data, 2)); // 4 x 1, 8 x 0, 1, 3 x 0
	for (u8 i = 2; i < 35; ++i) // 265 x 1
		CHECK(2, g_RAM[i] == 0xFF);
	CHECK(3, (g_RAM[35] == 0x80) && (g_RAM[36] == EMPTY)); // 1, 7 x 0
	return 0;
}

u8 Test_16K()
{
	VDP_SetMode(VDP_MODE_SCREEN1);
	TRY_16K(1, RLEb);
	return 0;
}
#else
TEST(RLE0)
TEST(RLE4)
TEST(RLE8)

void RLEp_Test1(const void* source, void* dest) { RLEp_UnpackToRAM(source, dest); }
TO_VRAM(RLEp)
u8 Test_RLEp()
{
	CHECK(20, RLEp_UnpackToRAM(g_RLEp, g_RAM) == DATA_SIZE);
	return TestAll(RLEp_Test1, RLEp_Test, g_RLEp);
}

u8 Test_16K()
{
	VDP_SetMode(VDP_MODE_SCREEN1);
	TRY_16K(1, RLE0);
	TRY_16K(2, RLE4);
	TRY_16K(3, RLE8);
	TRY_16K(4, RLEp);
	return 0;
}
#endif

const Test g_Tests[] =
{
#if (TEST_PLE)
	{ "Pletter",      Test_Pletter },
#elif (TEST_BIT)
	{ "Bitbuster",    Test_Bitbuster },
	{ "Bitbuster 2",  Test_Bitbuster2 },
	{ "BB2 blocks",   Test_Blocks },
#elif (TEST_LZ)
	{ "LZ48",         Test_LZ48 },
	{ "ZX0",          Test_ZX0 },
#elif (TEST_BITS)
	{ "RLEb",         Test_RLEb },
	{ "RLEb bits",    Test_Bits },
#else
	{ "RLE0",         Test_RLE0 },
	{ "RLE4",         Test_RLE4 },
	{ "RLE8",         Test_RLE8 },
	{ "RLEp",         Test_RLEp },
#endif
	{ "16 KB",        Test_16K },
};

void main()
{
	RunTests("MSXgl unpacker tests", g_Tests, numberof(g_Tests));
}
