// Tests of the VGM and lVGM players with the data of every chip. The tests of
// a chip that is not there are skipped. The PSG data are read from the buffers
// of the PSG module.
#include "msxgl.h"
#include "psg.h"
#include "scc.h"
#include "msx-music.h"
#include "msx-audio.h"
#include "audio/opl4.h"
#include "audio/opna.h"
#include "vgm/vgm_player.h"
#include "vgm/lvgm_player.h"
#include "../test.h"

#define VOL(dev)					PSG_GetRegister(PSG_DEVICE_REG(dev, PSG_REG_AMP_A))
#define HEADER						((VGM_Header*)g_Buffer)
#define DATA						0x100

//=============================================================================
// VGM
//=============================================================================

// Prepare a song (its clocks have to be set by the test). It has to end with a
// long wait: the chips are muted at the end
void MakeVGM(const u8* data, u16 size)
{
	for (u16 i = 0; i < sizeof(g_Buffer); ++i)
		g_Buffer[i] = 0;
	g_Buffer[0] = 'V';
	g_Buffer[1] = 'g';
	g_Buffer[2] = 'm';
	g_Buffer[3] = ' ';
	HEADER->Version = 0x0170;
	HEADER->Data_offset = DATA - 0x34;
	for (u16 i = 0; i < size; ++i)
		g_Buffer[DATA + i] = data[i];
	PSG_Mute();
}

void PlayVGM()
{
	VGM_Play(g_Buffer, FALSE);
	VGM_SetFrequency60Hz();
	loop(i, 3)
		VGM_Decode();
}

u8 Test_VGMChips()
{
	MakeVGM(NULL, 0);
	CHECK(1, VGM_GetFileChips(g_Buffer) == 0);
	HEADER->AY8910_clock = 1789773;
	CHECK(2, VGM_GetFileChips(g_Buffer) == VGM_CHIP_PSG);
	HEADER->AY8910_clock |= 0x40000000;
	CHECK(3, VGM_GetFileChips(g_Buffer) == (VGM_CHIP_PSG | VGM_CHIP_PSG2));
	HEADER->AY8910_clock = 0;
	HEADER->YM3812_clock = 3579545;
	CHECK(4, VGM_GetFileChips(g_Buffer) == VGM_CHIP_OPL4);
	HEADER->YM2203_clock = 3579545;
	CHECK(5, VGM_GetFileChips(g_Buffer) == (VGM_CHIP_OPL4 | VGM_CHIP_OPNA));
	HEADER->YM2413_clock = 3579545;
	HEADER->Y8950_clock = 3579545;
	HEADER->K051649_clock = 1789773;
	CHECK(6, VGM_GetFileChips(g_Buffer) == (VGM_CHIP_OPL4 | VGM_CHIP_OPNA | VGM_CHIP_MSXMUSIC | VGM_CHIP_MSXAUDIO | VGM_CHIP_SCC));
	HEADER->K051649_clock |= 0x80000000;
	CHECK(7, VGM_GetFileChips(g_Buffer) & VGM_CHIP_SCCI);
	HEADER->Version = 0x0110; // The other clocks were not there yet
	CHECK(8, VGM_GetFileChips(g_Buffer) == VGM_CHIP_MSXMUSIC);
	return 0;
}

u8 Test_VGMDualPSG()
{
	static const u8 data[] = { 0xA0, 0x08, 0x05, 0xA0, 0x88, 0x07, 0xA0, 0x8E, 0x55, 0x61, 0xFF, 0xFF, 0x66 };
	MakeVGM(data, sizeof(data));
	HEADER->AY8910_clock = 1789773 | 0x40000000;
	PlayVGM();
	CHECK(1, VOL(0) == 5);
	CHECK(2, VOL(1) == 7);
	CHECK(3, g_PSG2_Regs.IOPortA != 0x55);
	VGM_Mute();
	CHECK(4, VOL(0) == 0);
	CHECK(5, VOL(1) == 0);
	return 0;
}

// The operands of the commands that are not supported are not commands
u8 Test_VGMSkip()
{
	static const u8 data[] =
	{
		0x50, 0x66,							// SN76489
		0x52, 0x66, 0x66,					// YM2612
		0xB0, 0x66, 0x66,					// RF5C68
		0xC0, 0x66, 0x66, 0x66,				// Sega PCM
		0xE0, 0x66, 0x66, 0x66, 0x66,		// Seek
		0x90, 0x66, 0x66, 0x66, 0x66,		// DAC stream
		0x92, 0x66, 0x66, 0x66, 0x66, 0x66,
		0x67, 0x66, 0x00, 0x04, 0x00, 0x00, 0x00, 0x66, 0x66, 0x66, 0x66, // Data block
		0xA0, 0x08, 0x0B,
		0x61, 0xFF, 0xFF, 0x66
	};
	MakeVGM(data, sizeof(data));
	HEADER->AY8910_clock = 1789773;
	PlayVGM();
	CHECK(1, VOL(0) == 0x0B);
	VGM_Stop();
	return 0;
}

// The sample of a data block, read from the RAM of the chip
u8 Test_VGMOPNA()
{
	static const u8 data[] =
	{
		0x67, 0x66, 0x81, 0x10, 0x00, 0x00, 0x00, // YM2608 ADPCM
		0x00, 0x00, 0x04, 0x00, 0x20, 0x00, 0x00, 0x00, // Size of the memory, address
		0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC, 0xDE, 0xF0,
		0x56, 0x02, 0x44,					// SSG tone B
		0x61, 0xFF, 0xFF, 0x66
	};
	if (!OPNA_Initialize())
		return SKIPPED;
	MakeVGM(data, sizeof(data));
	HEADER->YM2608_clock = 7987200;
	PlayVGM();
	CHECK(1, OPNA_GetPart0Register(OPNA_REG_SSG_TONE_B_L) == 0x44);
	OPNA_SetPart1Register(OPNA_REG_ADPCM_CTRL1, OPNA_F_ADPCM_RESET);
	OPNA_SetPart1Register(OPNA_REG_ADPCM_CTRL1, OPNA_F_ADPCM_MEM);
	OPNA_SetPart1Register(OPNA_REG_ADPCM_START_L, 0x20 / 4);
	OPNA_SetPart1Register(OPNA_REG_ADPCM_START_H, 0);
	OPNA_SetPart1Register(OPNA_REG_ADPCM_STOP_L, 0x20 / 4 + 1);
	OPNA_SetPart1Register(OPNA_REG_ADPCM_STOP_H, 0);
	OPNA_GetPart1Register(OPNA_REG_ADPCM_DATA);
	OPNA_GetPart1Register(OPNA_REG_ADPCM_DATA);
	loop(i, 8)
		CHECK(2, OPNA_GetPart1Register(OPNA_REG_ADPCM_DATA) == data[15 + i]);
	OPNA_ADPCMStop();
	VGM_Stop();
	return 0;
}

u8 Test_VGMOPL4()
{
	static const u8 data[] =
	{
		0x67, 0x66, 0x87, 0x0C, 0x00, 0x00, 0x00, // YMF278B RAM
		0x00, 0x00, 0x20, 0x00, 0x40, 0x00, 0x00, 0x00,
		0x12, 0x34, 0x56, 0x78,
		0xD0, 0x00, 0xA2, 0x41,				// FM part 0
		0xD0, 0x01, 0xA3, 0x42,				// FM part 1
		0xD0, 0x02, 0x52, 0x31,				// Wave
		0x61, 0xFF, 0xFF, 0x66
	};
	if (!OPL4_Initialize(OPL4_MODE_OPL4))
		return SKIPPED;
	MakeVGM(data, sizeof(data));
	HEADER->YMF278B_clock = 33868800;
	PlayVGM();
	CHECK(1, OPL4_GetPart0Register(0xA2) == 0x41);
	CHECK(2, OPL4_GetPart1Register(0xA3) == 0x42);
	CHECK(3, (OPL4_GetWaveRegister(0x52) & 0xFE) == 0x30);
	OPL4_WaveStartMemAccess();
	OPL4_WaveSetMemAddr(0x20, 0x0040);
	loop(i, 4)
		CHECK(4, Port_Read(P_OPL4_WAV_DATA) == data[15 + i]);
	OPL4_WaveEndMemAccess();
	VGM_Stop();
	return 0;
}

// OPL2 songs are for both sides, with the 4 first waveforms
u8 Test_VGMOPL2()
{
	static const u8 data[] = { 0x5A, 0xC1, 0x04, 0x5A, 0xE1, 0x07, 0x5A, 0xA1, 0x66, 0x61, 0xFF, 0xFF, 0x66 };
	if (!OPL4_Initialize(OPL4_MODE_OPL4))
		return SKIPPED;
	MakeVGM(data, sizeof(data));
	HEADER->YM3812_clock = 3579545;
	PlayVGM();
	CHECK(1, OPL4_GetPart0Register(0xC1) == 0x34);
	CHECK(2, OPL4_GetPart0Register(0xE1) == 0x03);
	CHECK(3, OPL4_GetPart0Register(0xA1) == 0x66);
	CHECK(4, OPL4_GetPart0Register(0xC8) == 0x30); // Set by VGM_Play
	VGM_Stop();
	return 0;
}

//=============================================================================
// lVGM
//=============================================================================

void PlayLVGM(const u8* data)
{
	PSG_Mute();
	LVGM_Play(data, FALSE);
}

// Number of frames until the end of the song
u16 CountFrames()
{
	u16 count = 0;
	while (LVGM_IsPlaying() && (count < 1000))
	{
		LVGM_Decode();
		count++;
	}
	return count;
}

u8 Test_LVGMWait()
{
	static const u8 one[] = { 'l', 'V', 'G', 'M', 0, 0x00, 0xE0, 0xE0, 0xFF };
	static const u8 wait[] = { 'l', 'V', 'G', 'M', 0, 0x00, 0xE0, 0xFC, 99, 0x65, 0xE0, 0xFF };
	PlayLVGM(one);
	u16 ref = CountFrames();
	PlayLVGM(wait);
	loop(i, 100)
		LVGM_Decode();
	CHECK(1, VOL(0) == 0);
	LVGM_Decode();
	LVGM_Decode();
	CHECK(2, VOL(0) == 5);
	PlayLVGM(wait);
	CHECK(3, CountFrames() == ref + 100); // nn + 1
	return 0;
}

u8 Test_LVGMPSG2()
{
	// Volume A of both PSG, and back to the first one
	static const u8 data[] = { 'l', 'V', 'G', 'M', LVGM_OPTION_DEVICE, LVGM_CHIP_PSG | LVGM_CHIP_PSG2, 0x00,
		0x65, 0xF5, 0x67, 0x04, 0x99, 0xF0, 0x89, 0xE0, 0xFF };
	CHECK(1, LVGM_GetFileDevices(data) == (LVGM_CHIP_PSG | LVGM_CHIP_PSG2));
	PlayLVGM(data);
	LVGM_Decode();
	CHECK(2, VOL(0) == 5);
	CHECK(3, VOL(1) == 7);
	CHECK(4, PSG_GetRegister(PSG_REG_AMP_B) == 9);
	CHECK(5, PSG_GetRegister(PSG2_REG(PSG_REG_AMP_B)) == 0);
	CHECK(6, PSG_GetRegister(PSG2_REG(PSG_REG_TONEF_C)) == 0x99);
	LVGM_Stop();
	return 0;
}

u8 Test_LVGMReplay()
{
	// 6 bytes: volumes 1, 2, 3 of channel A; then again, after volume 4
	static const u8 data[] = { 'l', 'V', 'G', 'M', 0, 0x00,
		0x61, 0xE0, 0x62, 0xE0, 0x63, 0xE0, 0x64, 0xE0, 0xFB, 1, 8, 0, 0x65, 0xE0, 0xFF };
	static const u8 volumes[] = { 1, 2, 3, 4, 1, 2, 3, 5 };
	PlayLVGM(data);
	loop(i, numberof(volumes))
	{
		LVGM_Decode();
		CHECK(1 + i, VOL(0) == volumes[i]);
	}
	LVGM_Decode();
	CHECK(9, !LVGM_IsPlaying());
	return 0;
}

u8 Test_LVGMOPL4()
{
	static const u8 data[] = { 'l', 'V', 'G', 'M', LVGM_OPTION_DEVICE, LVGM_CHIP_OPL4,
		0xF6, 0xDF, 0x80, 0x00, 0x20, 0x03, 0x00, 0xFF, 0xFE, 0xFD, 0xFC, // Wave memory
		0x01, 0xA2, 0x51, 0xA3, 0x52, 0x40, 0xA4, 0x53, 0x80, 0x53, 0x41, 0xE0, 0xFF };
	CHECK(1, LVGM_GetFileDevices(data) == LVGM_CHIP_OPL4);
	if (!OPL4_Initialize(OPL4_MODE_OPL4))
		return SKIPPED;
	PlayLVGM(data);
	LVGM_Decode();
	CHECK(2, OPL4_GetPart0Register(0xA2) == 0x51);
	CHECK(3, OPL4_GetPart0Register(0xA3) == 0x52);
	CHECK(4, OPL4_GetPart1Register(0xA4) == 0x53);
	CHECK(5, (OPL4_GetWaveRegister(0x53) & 0xFE) == 0x40);
	OPL4_WaveStartMemAccess();
	OPL4_WaveSetMemAddr(0x20, 0x0080);
	loop(i, 4)
		CHECK(6, Port_Read(P_OPL4_WAV_DATA) == (u8)(0xFF - i));
	OPL4_WaveEndMemAccess();
	LVGM_Stop();
	return 0;
}

u8 Test_LVGMOPNA()
{
	static const u8 data[] = { 'l', 'V', 'G', 'M', LVGM_OPTION_DEVICE, LVGM_CHIP_OPNA,
		0xF7, 0xD0, 0x00, 0x11, 0x02, 0x33, // R#0-2
		0xC0, 0x08, 0x06, // R#8-10
		0xBF, 0xBD, 0x10, 0x00, 0x00, 0xFF, 0xFE, 0xFD, 0xFC, // ADPCM
		0xBE, 0x04, 0x77, 0xE0, 0xFF };
	CHECK(1, LVGM_GetFileDevices(data) == LVGM_CHIP_OPNA);
	if (!OPNA_Initialize())
		return SKIPPED;
	PlayLVGM(data);
	LVGM_Decode();
	CHECK(2, OPNA_GetPart0Register(0) == 0x11);
	CHECK(3, OPNA_GetPart0Register(2) == 0x33);
	CHECK(4, OPNA_GetPart0Register(8) == 6);
	CHECK(5, OPNA_GetPart0Register(10) == 6);
	CHECK(6, OPNA_GetPart0Register(4) == 0x77);
	LVGM_Stop();
	return 0;
}

u8 Test_LVGMAudio()
{
	// Copy, load of a sample then one register: the data after them are still read
	static const u8 data[] = { 'l', 'V', 'G', 'M', LVGM_OPTION_DEVICE, LVGM_CHIP_PSG | LVGM_CHIP_MSXAUDIO, 0x00,
		0xF2, 0xD0, 0xA0, 0x01, 0x02, 0x03, 0xCF, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xA3, 0x04,
		0xF0, 0x6A, 0xE0, 0xFF };
	PlayLVGM(data);
	LVGM_Decode();
	CHECK(1, VOL(0) == 0x0A);
	LVGM_Decode();
	CHECK(2, !LVGM_IsPlaying());
	return 0;
}

const Test g_Tests[] =
{
	{ "VGM chips",    Test_VGMChips },
	{ "VGM 2 PSG",    Test_VGMDualPSG },
	{ "VGM skip",     Test_VGMSkip },
	{ "VGM OPNA",     Test_VGMOPNA },
	{ "VGM OPL4",     Test_VGMOPL4 },
	{ "VGM OPL2",     Test_VGMOPL2 },
	{ "lVGM wait",    Test_LVGMWait },
	{ "lVGM 2 PSG",   Test_LVGMPSG2 },
	{ "lVGM replay",  Test_LVGMReplay },
	{ "lVGM OPL4",    Test_LVGMOPL4 },
	{ "lVGM OPNA",    Test_LVGMOPNA },
	{ "lVGM OPL1",    Test_LVGMAudio },
};

void main()
{
	PSG_Initialize();
	VGM_Initialize();
	LVGM_Initialize();
	RunTests("MSXgl sound tests: VGM/lVGM", g_Tests, numberof(g_Tests));
}
