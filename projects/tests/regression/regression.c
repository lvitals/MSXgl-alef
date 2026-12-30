// Regression tests of the engine. No hardware is needed besides an MSX2; the
// V9990 test is skipped without a V9990. Each test returns 0, or the number of
// its first check that failed.
#include "msxgl.h"
#include "psg.h"
#include "string.h"
#include "scroll.h"
#include "v9990.h"
#include "game/menu.h"
#include "device/joymega.h"
#include "device/ninjatap.h"
#include "vgm/vgm_player.h"
#include "vgm/lvgm_player.h"
#include "font/font_mgl_sys1.h"
#include "../test.h"

u8 Print_MergeColor(u8 color); // Not in print.h

//=============================================================================
// TOOLS
//=============================================================================

// Tell if the interrupts are enabled
__NAKED u8 IsInterruptEnabled()
{
	__asm
		ld a,i	// P/V = IFF2
		ld hl,1
		ret pe
		dec l
		ret
	__endasm;
}

// Tell if a RAM area has the same value everywhere
bool IsRAMFilled(const u8* ptr, u16 size, u8 val)
{
	while (size--)
		if (*ptr++ != val)
			return FALSE;
	return TRUE;
}

void ClearBuffer(u8 val)
{
	for (u16 i = 0; i < sizeof(g_Buffer); ++i)
		g_Buffer[i] = val;
}

//=============================================================================
// MEMORY AND CRASHES
//=============================================================================

u8 Test_FastFill()
{
	static const u16 sizes[] = { 1, 15, 16, 17, 4095, 4096, 4097, 4111, 4112, 16384 };
	VDP_SetMode(VDP_MODE_SCREEN5);
	VDP_EnableDisplay(FALSE); // The fast fill needs it
	for (u8 i = 0; i < numberof(sizes); ++i)
	{
		u16 size = sizes[i];
		VDP_FillVRAM(0x55, 0, 0, size + 256);
		VDP_FastFillVRAM_16K(0xA5, 0, size);
		CHECK(i * 2 + 1, IsVRAMFilled(0, 0, size, 0xA5));
		CHECK(i * 2 + 2, IsVRAMFilled(size, 0, 256, 0x55));
	}
	VDP_EnableDisplay(TRUE);
	return 0;
}

u8 Test_DynamicMerge()
{
	Mem_DynamicInitialize(g_Buffer, 256);
	void* a = Mem_DynamicAlloc(40);
	void* b = Mem_DynamicAlloc(50);
	void* c = Mem_DynamicAlloc(60);
	CHECK(1, a && b && c);
	Mem_DynamicFree(a);
	Mem_DynamicFree(b);
	Mem_DynamicFree(c);
	Mem_DynamicMerge();
	CHECK(2, Mem_DynamicAlloc(256 - sizeof(MemChunkHeader)) == a);

	// A used chunk between free ones is kept
	Mem_DynamicInitialize(g_Buffer, 256);
	a = Mem_DynamicAlloc(40);
	b = Mem_DynamicAlloc(50);
	Mem_DynamicFree(a);
	Mem_DynamicMerge();
	CHECK(3, Mem_GetDynamicSize(b) == 50);
	CHECK(4, Mem_DynamicAlloc(40) == a);
	return 0;
}

#if (PRINT_USE_32B)
bool IsPrinted(i32 val, const c8* str)
#else
bool IsPrinted(i16 val, const c8* str)
#endif
{
	g_TextLen = 0;
	Print_SetPosition(0, 0);
	Print_DrawInt(val);
	g_Text[g_TextLen] = 0;
	const c8* ptr = g_Text;
	while (*ptr && (*ptr == *str))
	{
		ptr++;
		str++;
	}
	return *ptr == *str;
}

u8 Test_DrawInt()
{
	VDP_SetMode(VDP_MODE_SCREEN0);
	Print_SetTextFont(PRINT_DEFAULT_FONT, 1);
	PRINT_DATA.DrawChar = CaptureChar;
	CHECK(1, IsPrinted(0, "0"));
	CHECK(2, IsPrinted(-1, "-1"));
	CHECK(3, IsPrinted(10, "10"));
	CHECK(4, IsPrinted(32767, "32767"));
	CHECK(5, IsPrinted(-32767 - 1, "-32768"));
#if (PRINT_USE_32B)
	CHECK(6, IsPrinted(12345678, "12345678"));
	CHECK(7, IsPrinted(2147483647, "2147483647"));
	CHECK(8, IsPrinted(-2147483647 - 1, "-2147483648"));
#endif
	return 0;
}

u8 Test_MemSet()
{
	static const u16 sizes[] = { 1, 2, 3, 255, 256, 257 };
	for (u8 i = 0; i < numberof(sizes); ++i)
	{
		u16 size = sizes[i];
		ClearBuffer(0x55);
		Mem_Set(0xA5, g_Buffer + 1, size);
		CHECK(i + 1, (g_Buffer[0] == 0x55) && IsRAMFilled(g_Buffer + 1, size, 0xA5)
			&& IsRAMFilled(g_Buffer + 1 + size, sizeof(g_Buffer) - 1 - size, 0x55));
	}
	return 0;
}

u8 Test_MemFastSet()
{
	static const u16 sizes[] = { 1, 2, 16, 17, 18, 256, 257 };
	for (u8 i = 0; i < numberof(sizes); ++i)
	{
		u16 size = sizes[i];
		ClearBuffer(0x55);
		Mem_FastSet(0xA5, g_Buffer + 1, size);
		CHECK(i + 1, (g_Buffer[0] == 0x55) && IsRAMFilled(g_Buffer + 1, size, 0xA5)
			&& IsRAMFilled(g_Buffer + 1 + size, sizeof(g_Buffer) - 1 - size, 0x55));
	}
	return 0;
}

// Without a 6-button pad: the interrupts must be enabled again
u8 Test_JoyMega()
{
	EnableInterrupt();
	Halt();
	JoyMega_Read6(INPUT_PORT1);
	u8 ei = IsInterruptEnabled();
	EnableInterrupt();
	CHECK(1, ei);
	return 0;
}

u8 Test_NinjaTap()
{
	EnableInterrupt();
	Halt();
	NTap_CheckMGL();
	u8 ei = IsInterruptEnabled();
	EnableInterrupt();
	CHECK(1, ei);
	Halt();
	NTap_CheckDM();
	ei = IsInterruptEnabled();
	EnableInterrupt();
	CHECK(2, ei);
	return 0;
}

//=============================================================================
// WRONG RESULTS
//=============================================================================

u8 Test_BitIsSet()
{
	volatile u8 val = 0b10000100;
	CHECK(1, BIT_ISSET(val, 2));
	CHECK(2, BIT_ISSET(val, 7));
	CHECK(3, !BIT_ISSET(val, 0));
	val = 0b00000001;
	CHECK(4, BIT_ISSET(val, 0));
	CHECK(5, !BIT_ISSET(val, 2));
	return 0;
}

u8 Test_MemSet16()
{
	ClearBuffer(0x55);
	Mem_Set_16b(0x1234, g_Buffer, 8);
	for (u8 i = 0; i < 4; ++i)
		CHECK(i + 1, ((u16*)g_Buffer)[i] == 0x1234);
	CHECK(5, g_Buffer[8] == 0x55);
	return 0;
}

u8 Test_MergeColor()
{
	VDP_SetMode(VDP_MODE_SCREEN6);
	CHECK(1, Print_MergeColor(0) == 0x00);
	CHECK(2, Print_MergeColor(1) == 0x55);
	CHECK(3, Print_MergeColor(2) == 0xAA);
	CHECK(4, Print_MergeColor(3) == 0xFF);
	return 0;
}

u8 Test_Backspace()
{
	VDP_SetMode(VDP_MODE_SCREEN5);
	Print_SetBitmapFont(PRINT_DEFAULT_FONT);
	Print_SetColor(0xF, 0x4);
	PRINT_DATA.UnitX = 8;
	PRINT_DATA.UnitY = 8;
	VDP_FillVRAM(0x11, 0, 0, 128 * 16);
	Print_SetPosition(80, 0);
	Print_Backspace(2);
	CHECK(1, PRINT_DATA.CursorX == 64);
	CHECK(2, IsVRAMFilled(0, 0, 32, 0x11));
	CHECK(3, IsVRAMFilled(32, 0, 8, 0x44));
	CHECK(4, IsVRAMFilled(40, 0, 128 - 8, 0x11));
	CHECK(5, IsVRAMFilled(7 * 128 + 32, 0, 8, 0x44));
	CHECK(6, IsVRAMFilled(7 * 128 + 40, 0, 128, 0x11));
	return 0;
}

const c8* Menu_Value(u8 op, i8 value)
{
	op;
	value;
	return "A";
}

u8 Menu_NoInput() { return 0; }

u8 Test_Menu()
{
	static MenuItem items[1];
	static Menu menu;
	items[0].Text = "";
	items[0].Type = MENU_ITEM_UPDATE;
	items[0].Action = (void*)Menu_Value;
	items[0].Value = 0;
	menu.Title = NULL;
	menu.Items = items;
	menu.ItemNum = 1;
	menu.Callback = NULL;

	VDP_SetMode(VDP_MODE_SCREEN1);
	Print_SetTextFont(PRINT_DEFAULT_FONT, 1);
	Menu_SetScreenWidth(32); // Kept by the initialization
	Menu_Initialize(&menu);
	Menu_SetInputCallback(Menu_NoInput);
	Menu_Display(0);
	VDP_FillVRAM(0xEE, g_ScreenLayoutLow, g_ScreenLayoutHigh, 32 * 24);
	Menu_Update();
	CHECK(1, IsVRAMFilled(g_ScreenLayoutLow + MENU_FRAME_Y * 32, g_ScreenLayoutHigh, 32, 0xEE));
	CHECK(2, VDP_Peek(g_ScreenLayoutLow + MENU_ITEM_Y * 32 + MENU_FRAME_X, g_ScreenLayoutHigh) == MENU_CHAR_CLEAR);
	CHECK(3, VDP_Peek(g_ScreenLayoutLow + MENU_ITEM_Y * 32 + MENU_ITEM_X, g_ScreenLayoutHigh) != MENU_CHAR_CLEAR);
	return 0;
}

u8 Test_ScrollMask()
{
	VDP_SetMode(VDP_MODE_SCREEN4);
	VDP_FillVRAM(0x55, g_SpritePatternLow, g_SpritePatternHigh, 32 * 3);
	u8 num = Scroll_Initialize((u16)g_Buffer);
	CHECK(1, IsVRAMFilled(g_SpritePatternLow, g_SpritePatternHigh, 32, 0x55));
	CHECK(2, IsVRAMFilled(g_SpritePatternLow + SCROLL_MASK_PATTERN * 8, g_SpritePatternHigh, 32, 0xFF));
	CHECK(3, IsVRAMFilled(g_SpritePatternLow + SCROLL_MASK_PATTERN * 8 + 32, g_SpritePatternHigh, 32, 0x55));
	CHECK(4, num);
	for (u8 i = 0; i < num; ++i)
		CHECK(5, VDP_Peek(g_SpriteAttributeLow + i * 4 + 2, g_SpriteAttributeHigh) == SCROLL_MASK_PATTERN);
	return 0;
}

u8 Test_VAddr()
{
	volatile u32 addr = 0x1F234;
	CHECK(1, VADDR_HI(addr) == 1);
	CHECK(2, VADDR_LO(addr) == 0xF234);
	return 0;
}

u8 Test_Mixer()
{
	DisableInterrupt(); // The BIOS uses the PSG to read the joysticks
#if (PSG_ACCESS == PSG_DIRECT)
	PSG_SetRegister(PSG_REG_MIXER, 0b10111111);
#endif
	PSG_SetMixer(0b00001001);
	u8 mix = PSG_GetRegister(PSG_REG_MIXER);
	PSG_SetRegister(PSG_REG_MIXER, 0b10111111);
	EnableInterrupt();
	CHECK(1, (mix & 0b00111111) == 0b00110110);
#if (PSG_ACCESS == PSG_DIRECT)
	CHECK(2, (mix & 0b11000000) == 0b10000000);
#endif
	return 0;
}

// What the module wrote is read back
u8 Test_PSGRead()
{
	DisableInterrupt();
	PSG_SetTone(PSG_CHANNEL_B, 0xABC);
	PSG_SetRegister(PSG_REG_NOISE, 0x15);
	PSG_SetMixer(0b00001001);
	PSG_SetVolume(PSG_CHANNEL_B, 9);
	PSG_SetVolume(PSG_CHANNEL_C, 6);
	PSG_EnableEnvelope(PSG_CHANNEL_C, TRUE);
	PSG_SetEnvelope(0x1234);
	PSG_SetShape(0x0A);
	u16 tone = PSG_GetTone(PSG_CHANNEL_B);
	u8 noise = PSG_GetNoise();
	u8 mixer = PSG_GetMixer();
	u8 volB = PSG_GetVolume(PSG_CHANNEL_B);
	u8 volC = PSG_GetVolume(PSG_CHANNEL_C);
	u16 envelope = PSG_GetEnvelope();
	u8 shape = PSG_GetShape();
	PSG_Mute();
	PSG_SetMixer(0);
	EnableInterrupt();
	CHECK(1, tone == 0xABC);
	CHECK(2, noise == 0x15);
	CHECK(3, mixer == 0b00001001);
	CHECK(4, volB == 9);
	CHECK(5, volC & PSG_F_ENV);
	CHECK(6, envelope == 0x1234);
	CHECK(7, shape == 0x0A);
	return 0;
}

// The pattern on the screen is the one of the character in the font
bool IsDrawn(const u8* font, u8 x, u8 chr)
{
	u8 idx;
	u8 pattern[8];
	VDP_ReadVRAM(g_ScreenLayoutLow + x, 0, &idx, 1);
	VDP_ReadVRAM(g_ScreenPatternLow + idx * 8, 0, pattern, 8);
	for (u8 i = 0; i < 8; ++i)
		if (pattern[i] != font[4 + (chr - font[2]) * 8 + i])
			return FALSE;
	return TRUE;
}

u8 Test_FontSys1()
{
	VDP_SetMode(VDP_MODE_SCREEN1);
	VDP_ClearVRAM();
	Print_SetTextFont(g_Font_MGL_Sys1, 1);
	Print_DrawTextAt(0, 0, "A_z");
	CHECK(1, IsDrawn(g_Font_MGL_Sys1, 0, 'A'));
	CHECK(2, IsDrawn(g_Font_MGL_Sys1, 1, '_'));
	CHECK(3, IsDrawn(g_Font_MGL_Sys1, 2, 'Z')); // It has no lower case
	return 0;
}

u8 Test_KeyboardBuffer()
{
	u8* kbNew = g_InputBufferNew;
	u8* kbOld = g_InputBufferOld;
	ClearBuffer(0x00); // Every key pressed
	Keyboard_SetBuffer(g_Buffer, g_Buffer + 16);
	bool space = Keyboard_IsKeyPressed(KEY_SPACE);
	Keyboard_Update();
	bool push = Keyboard_IsKeyPushed(KEY_SPACE);
	Keyboard_SetBuffer(kbNew, kbOld);
	CHECK(1, !space);
	CHECK(2, !push);
	return 0;
}

u8 Test_V9990()
{
	V9_SetRegister(6, V9_R06_BPP_8 | V9_R06_WIDH_1024);
	if (V9_GetRegister(6) != (V9_R06_BPP_8 | V9_R06_WIDH_1024))
		return SKIPPED;
	CHECK(1, V9_GetBPP() == V9_R06_BPP_8);
	CHECK(2, V9_GetImageSpaceWidth() == V9_R06_WIDH_1024);
	V9_SetBPP(V9_R06_BPP_4);
	V9_SetImageSpaceWidth(V9_R06_WIDH_2048);
	CHECK(3, V9_GetBPP() == V9_R06_BPP_4);
	CHECK(4, V9_GetImageSpaceWidth() == V9_R06_WIDH_2048);
	// R#13 is write only: to be read with a debugger, 0xE0 expected
	V9_SetColorMode(V9_COLOR_BYUVP);
	CHECK(5, V9_GetBPP() == V9_R06_BPP_8);
	return 0;
}

//=============================================================================
// MUSIC
//=============================================================================

#define VOL_A						PSG_REG_AMP_A

u8 ReadPSG(u8 reg)
{
	DisableInterrupt();
	u8 val = PSG_GetRegister(reg);
	EnableInterrupt();
	return val;
}

// Volume of the first channel, without the unused bits
u8 ReadVolume() { return ReadPSG(VOL_A) & 0x1F; }

void WritePSG(u8 reg, u8 val)
{
	DisableInterrupt();
	PSG_SetRegister(reg, val);
	EnableInterrupt();
}

void DecodeLVGM()
{
	DisableInterrupt();
	LVGM_Decode();
	EnableInterrupt();
}

void DecodeVGM()
{
	DisableInterrupt();
	VGM_Decode();
	EnableInterrupt();
}

// Volume 5, one frame, end
const u8 g_MusicNote[] = { 'l', 'V', 'G', 'M', 0, 0x3F, 0x65, 0xE0, 0xFF };
// Shape 10, mixer from its opcode then from the default value
const u8 g_MusicRegs[] = { 'l', 'V', 'G', 'M', 0, 0x3F, 0xCA, 0x07, 0x7E, 0xE0, 0xD7, 0xE0, 0xFF };
// Volume 1, loop mark, volume 2, one frame, end
const u8 g_MusicLoop[] = { 'l', 'V', 'G', 'M', 0, 0x3F, 0x61, 0xFE, 0x62, 0xE0, 0xFF };
// Notification 0xE0, volume 3, one frame, end
const u8 g_MusicNotify[] = { 'l', 'V', 'G', 'M', 0, 0x3F, 0xFD, 0xE0, 0x63, 0xE0, 0xFF };
// Where the notification jumps
const u8 g_MusicJump[] = { 0x65, 0xE0, 0xFF };

u8 Test_LVGMStop()
{
	CHECK(1, LVGM_Play(g_MusicNote, FALSE));
	DecodeLVGM();
	CHECK(2, ReadVolume() == 5);
	LVGM_Stop();
	CHECK(3, g_LVGM_Pointer == g_MusicNote + 6);
	CHECK(4, ReadVolume() == 0);
	LVGM_Resume();
	CHECK(5, ReadVolume() == 0); // Not the note before the stop
	DecodeLVGM();
	CHECK(6, ReadVolume() == 5);
	DecodeLVGM(); // End of the music
	CHECK(7, !LVGM_IsPlaying());
	CHECK(8, ReadVolume() == 0);
	return 0;
}

u8 Test_LVGMResume()
{
	LVGM_Play(g_MusicNote, FALSE);
	DecodeLVGM();
	LVGM_Pause();
	CHECK(1, ReadVolume() == 0);
	LVGM_Resume();
	CHECK(2, ReadVolume() == 5);
	CHECK(3, LVGM_IsPlaying());
	LVGM_Stop();
	return 0;
}

u8 Test_LVGMRegs()
{
	LVGM_Play(g_MusicRegs, FALSE);
	DecodeLVGM();
	CHECK(1, ReadPSG(PSG_REG_SHAPE) == 10);
	CHECK(2, ReadPSG(PSG_REG_MIXER) == 0xBE);
	DecodeLVGM();
	CHECK(3, ReadPSG(PSG_REG_MIXER) == 0xBF);
	LVGM_Stop();
	return 0;
}

u8 Test_LVGMLoop()
{
	LVGM_Play(g_MusicLoop, TRUE);
	DecodeLVGM();
	CHECK(1, ReadVolume() == 2);
	WritePSG(VOL_A, 9);
	DecodeLVGM();
	CHECK(2, ReadVolume() == 2);
	CHECK(3, LVGM_IsPlaying());
	LVGM_Stop();
	return 0;
}

bool Notify_Continue(u8 id) { id; return TRUE; }
bool Notify_Jump(u8 id)
{
	if (id != 0xE0)
		return TRUE;
	LVGM_SetPointer(g_MusicJump);
	return FALSE;
}

u8 Test_LVGMNotify()
{
	LVGM_NotifyCB prev = g_LVGM_Callback;
	LVGM_SetNotifyCallback(Notify_Continue);
	LVGM_Play(g_MusicNotify, FALSE);
	DecodeLVGM();
	u8 vol1 = ReadVolume();
	LVGM_SetNotifyCallback(Notify_Jump);
	LVGM_Play(g_MusicNotify, FALSE);
	DecodeLVGM();
	u8 vol2 = ReadVolume();
	LVGM_Stop();
	LVGM_SetNotifyCallback(prev);
	CHECK(1, vol1 == 3);
	CHECK(2, vol2 == 5);
	return 0;
}

// Make a VGM music in the buffer
void MakeVGM(const u8* data, u8 size)
{
	ClearBuffer(0);
	VGM_Header* header = (VGM_Header*)g_Buffer;
	g_Buffer[0] = 'V';
	g_Buffer[1] = 'g';
	g_Buffer[2] = 'm';
	g_Buffer[3] = ' ';
	header->Version = 0x0151;
	header->AY8910_clock = 1789773;
	header->Data_offset = 0x100 - 0x34;
	for (u8 i = 0; i < size; ++i)
		g_Buffer[0x100 + i] = data[i];
	VGM_Play(g_Buffer, TRUE);
	VGM_SetFrequency60Hz();
}

u8 Test_VGMRegs()
{
	static const u8 data[] = { 0xA0, 0x07, 0x3E, 0xA0, 0x0F, 0x00, 0x62, 0x66 };
	u8 port = ReadPSG(15);
	MakeVGM(data, sizeof(data));
	g_Buffer[0x105] = ~port;
	DecodeVGM();
	u8 newPort = ReadPSG(15);
	WritePSG(15, port);
	CHECK(1, ReadPSG(PSG_REG_MIXER) == 0xBE);
	CHECK(2, newPort == port);
	VGM_Stop();
	return 0;
}

u8 Test_VGMResume()
{
	static const u8 data[] = { 0xA0, 0x08, 0x05, 0x62, 0x66 };
	MakeVGM(data, sizeof(data));
	DecodeVGM();
	CHECK(1, ReadVolume() == 5);
	VGM_Pause();
	CHECK(2, ReadVolume() == 0);
	VGM_Resume();
	CHECK(3, ReadVolume() == 5);
	VGM_Stop();
	VGM_Resume();
	CHECK(4, ReadVolume() == 0);
	DecodeVGM();
	CHECK(5, ReadVolume() == 5);
	VGM_Stop();
	return 0;
}

// Without a loop point the whole music is repeated, from its first command
u8 Test_VGMLoop()
{
	static const u8 data[] = { 0xA0, 0x08, 0x05, 0x62, 0x66 };
	MakeVGM(data, sizeof(data));
	DecodeVGM();
	WritePSG(VOL_A, 9);
	DecodeVGM();
	CHECK(1, VGM_IsPlaying());
	CHECK(2, ReadVolume() == 5);
	VGM_Stop();
	return 0;
}

u8 Test_VGMWait()
{
	static const u8 data[] = { 0x7F, 0x70, 0x62, 0x66 };
	MakeVGM(data, sizeof(data));
	DecodeVGM();
	CHECK(1, g_VGM_WaitCount == 17);
	VGM_Stop();
	return 0;
}

//=============================================================================
// MAIN
//=============================================================================

const Test g_Tests[] =
{
	{ "FastFillVRAM",   Test_FastFill },
	{ "DynamicMerge",   Test_DynamicMerge },
	{ "DrawInt",        Test_DrawInt },
	{ "Mem_Set",        Test_MemSet },
	{ "Mem_FastSet",    Test_MemFastSet },
	{ "JoyMega EI",     Test_JoyMega },
	{ "NinjaTap EI",    Test_NinjaTap },
	{ "BIT_ISSET",      Test_BitIsSet },
	{ "Mem_Set_16b",    Test_MemSet16 },
	{ "MergeColor",     Test_MergeColor },
	{ "Backspace",      Test_Backspace },
	{ "Menu_Update",    Test_Menu },
	{ "Scroll mask",    Test_ScrollMask },
	{ "VADDR_HI",       Test_VAddr },
	{ "PSG mixer",      Test_Mixer },
	{ "PSG read",       Test_PSGRead },
	{ "Font Sys1",      Test_FontSys1 },
	{ "Keyb. buffer",   Test_KeyboardBuffer },
	{ "V9990",          Test_V9990 },
	{ "lVGM stop",      Test_LVGMStop },
	{ "lVGM resume",    Test_LVGMResume },
	{ "lVGM regs",      Test_LVGMRegs },
	{ "lVGM loop",      Test_LVGMLoop },
	{ "lVGM notify",    Test_LVGMNotify },
	{ "VGM regs",       Test_VGMRegs },
	{ "VGM resume",     Test_VGMResume },
	{ "VGM loop",       Test_VGMLoop },
	{ "VGM wait",       Test_VGMWait },
};

void main()
{
	RunTests("MSXgl regression tests", g_Tests, numberof(g_Tests));
}
