// Tests of the SCC, MSX-Music, MSX-Audio, OPL4 and OPNA modules. The tests of
// a chip that is not there are skipped, but the ones of its channels: they
// come from the values written.
#include "msxgl.h"
#include "scc.h"
#include "msx-music.h"
#include "msx-audio.h"
#include "audio/opl4.h"
#include "audio/opna.h"
#include "../test.h"

#define SAMPLE_SIZE					256

// Data of a sample, different for each test
void MakeSample(u8 seed)
{
	loop(i, 255)
		g_Buffer[i] = (i ^ seed) + (i << 3);
	g_Buffer[255] = seed;
}

//=============================================================================
// SCC
//=============================================================================

u8 Test_SCCChannel()
{
	SCC_Initialize();
	SCC_SetRegister(SCC_REG_VOL_1 + 0, 5);
	SCC_SetRegister(SCC_REG_VOL_1 + 4, 0xFC);
	SCC_SetRegister(SCC_REG_MIXER, 0b00010001);
	CHECK(1, SCC_GetChannelCount() == 5);
	CHECK(2, SCC_GetChannelVolume(0) == 5);
	CHECK(3, SCC_GetChannelVolume(4) == 12);
	SCC_SetRegister(SCC_REG_MIXER, 0b00010000);
	CHECK(4, SCC_GetChannelVolume(0) == 0);
	SCC_Mute();
	CHECK(5, SCC_GetChannelVolume(4) == 0);
	#if (SCC_USE_RESUME)
	SCC_Resume();
	CHECK(6, SCC_GetChannelVolume(4) == 12);
	#endif
	CHECK(7, SCC_GetChannelType(0) == CHANNEL_TYPE_WAVETABLE);
	SCC_Mute();
	return 0;
}

//=============================================================================
// MSX-MUSIC
//=============================================================================

u8 Test_MusicChannel()
{
	MSXMusic_Initialize();
	CHECK(1, MSXMusic_GetChannelCount() == 14);
	CHECK(2, MSXMusic_GetChannelVolume(3) == 0);
	MSXMusic_SetRegister(MSXMUSIC_REG_CTRL_1 + 3, 0x15);
	CHECK(3, MSXMusic_GetChannelVolume(3) == 15);
	CHECK(4, MSXMusic_GetChannelVolume(3) == 15); // Still on
	MSXMusic_SetRegister(MSXMUSIC_REG_CTRL_1 + 3, 0x05);
	CHECK(5, MSXMusic_GetChannelVolume(3) == 0);
	MSXMusic_SetRegister(MSXMUSIC_REG_CTRL_1 + 8, 0x15);
	MSXMusic_SetRegister(MSXMUSIC_REG_CTRL_1 + 8, 0x05);
	CHECK(6, MSXMusic_GetChannelVolume(8) == 15); // On since the last call
	CHECK(7, MSXMusic_GetChannelVolume(8) == 0);
	MSXMusic_SetRegister(MSXMUSIC_REG_RHYTHM, 0x20 | 0x10 | 0x01);
	CHECK(8, MSXMusic_GetChannelVolume(9) == 15); // Bass drum
	CHECK(9, MSXMusic_GetChannelVolume(10) == 0);
	CHECK(10, MSXMusic_GetChannelVolume(13) == 15); // Hi-hat
	MSXMusic_SetRegister(MSXMUSIC_REG_CTRL_1 + 8, 0x15);
	CHECK(11, MSXMusic_GetChannelVolume(8) == 0); // Used by the rhythm
	MSXMusic_SetRegister(MSXMUSIC_REG_RHYTHM, 0);
	CHECK(12, MSXMusic_GetChannelVolume(9) == 0);
	CHECK(13, MSXMusic_GetChannelType(8) == CHANNEL_TYPE_FM_INST);
	CHECK(14, MSXMusic_GetChannelType(9) == CHANNEL_TYPE_FM_RHYTHM);
	MSXMusic_Mute();
	return 0;
}

//=============================================================================
// MSX-AUDIO
//=============================================================================

u8 Test_AudioChannel()
{
	MSXAudio_Initialize();
	CHECK(1, MSXAudio_GetChannelCount() == 15);
	MSXAudio_SetRegister(MSXAUDIO_REG_CTRL_1 + 2, 0x21);
	CHECK(2, MSXAudio_GetChannelVolume(2) == 15);
	MSXAudio_SetRegister(MSXAUDIO_REG_CTRL_1 + 2, 0x01);
	CHECK(3, MSXAudio_GetChannelVolume(2) == 0);
	MSXAudio_SetRegister(MSXAUDIO_REG_RHYTHM, 0x20 | 0x08);
	CHECK(4, MSXAudio_GetChannelVolume(9) == 0);
	CHECK(5, MSXAudio_GetChannelVolume(10) == 15); // Snare drum
	MSXAudio_SetRegister(MSXAUDIO_REG_RHYTHM, 0);
	CHECK(6, MSXAudio_GetChannelType(14) == CHANNEL_TYPE_SAMPLE);
	CHECK(7, MSXAudio_GetChannelType(13) == CHANNEL_TYPE_FM_RHYTHM);
	MSXAudio_Mute();
	return 0;
}

// Load a sample, then read it
u8 CheckAudio(u16 addr, u8 seed)
{
	MakeSample(seed);
	MSXAudio_ADPCMLoad(g_Buffer, addr, SAMPLE_SIZE / 4);

	u16 stop = addr + SAMPLE_SIZE / 4 - 1;
	MSXAudio_SetRegister(MSXAUDIO_REG_ADPCM_CTRL, MSXAUDIO_F_ADPCM_RESET);
	MSXAudio_SetRegister(MSXAUDIO_REG_ADPCM_CTRL, MSXAUDIO_F_ADPCM_MEM);
	MSXAudio_SetRegister(MSXAUDIO_REG_START_L, (u8)addr);
	MSXAudio_SetRegister(MSXAUDIO_REG_START_H, (u8)(addr >> 8));
	MSXAudio_SetRegister(MSXAUDIO_REG_STOP_L, (u8)stop);
	MSXAudio_SetRegister(MSXAUDIO_REG_STOP_H, (u8)(stop >> 8));
	MSXAudio_GetRegister(MSXAUDIO_REG_ADPCM_DATA); // Two dummy reads
	MSXAudio_GetRegister(MSXAUDIO_REG_ADPCM_DATA);
	for (u16 i = 0; i < SAMPLE_SIZE; ++i)
		if (MSXAudio_GetRegister(MSXAUDIO_REG_ADPCM_DATA) != g_Buffer[i])
			return 1;
	MSXAudio_SetRegister(MSXAUDIO_REG_ADPCM_CTRL, MSXAUDIO_F_ADPCM_RESET);
	return 0;
}

u8 Test_AudioADPCM()
{
	if (!MSXAudio_Detect())
		return SKIPPED;
	CHECK(1, CheckAudio(0, 0x5A) == 0);
	CHECK(2, CheckAudio(0x1234, 0xA7) == 0);
	// Play it: the channel is on until the reset
	MSXAudio_SetRegister(MSXAUDIO_REG_START_L, 0x34);
	MSXAudio_SetRegister(MSXAUDIO_REG_START_H, 0x12);
	MSXAudio_SetRegister(MSXAUDIO_REG_STOP_L, 0x34 + SAMPLE_SIZE / 4 - 1);
	MSXAudio_SetRegister(MSXAUDIO_REG_STOP_H, 0x12);
	MSXAudio_SetRegister(0x10, 0x00); // 25 kHz
	MSXAudio_SetRegister(0x11, 0x80);
	MSXAudio_SetRegister(0x12, 0x40); // Volume
	MSXAudio_SetRegister(MSXAUDIO_REG_ADPCM_CTRL, MSXAUDIO_F_ADPCM_START | MSXAUDIO_F_ADPCM_MEM);
	CHECK(3, MSXAudio_GetChannelVolume(14) == 15);
	loop(i, 5) // The end of the sample gives no interruption
		Halt();
	MSXAudio_SetRegister(MSXAUDIO_REG_ADPCM_CTRL, MSXAUDIO_F_ADPCM_RESET);
	CHECK(4, MSXAudio_GetChannelVolume(14) == 0);
	MSXAudio_Mute();
	return 0;
}

//=============================================================================
// OPL4
//=============================================================================

u8 Test_OPL4Channel()
{
	bool found = OPL4_Initialize(OPL4_MODE_OPL4);
	CHECK(1, OPL4_GetChannelCount() == 47);
	OPL4_SetPart0Register(OPL4_REG_FNUM_H + 1, OPL4_F_KEY_ON);
	OPL4_SetPart1Register(OPL4_REG_FNUM_H + 8, OPL4_F_KEY_ON);
	CHECK(2, OPL4_GetChannelVolume(1) == 15);
	CHECK(3, OPL4_GetChannelVolume(17) == 15);
	CHECK(4, OPL4_GetChannelVolume(8) == 0);
	OPL4_SetPart0Register(OPL4_REG_FNUM_H + 1, 0);
	CHECK(5, OPL4_GetChannelVolume(1) == 0);
	CHECK(6, OPL4_GetChannelType(18) == CHANNEL_TYPE_FM_RHYTHM);
	CHECK(7, OPL4_GetChannelType(23) == CHANNEL_TYPE_SAMPLE);
	if (found)
	{
		OPL4_SetWaveRegister(OPL4_REG_WAV_TL + 4, 0x21); // Attenuation of 0x10
		OPL4_SetWaveRegister(OPL4_REG_WAV_KEY + 4, OPL4_F_WAV_KEY_ON);
		CHECK(8, OPL4_GetChannelVolume(18 + 5 + 4) == 13);
		OPL4_SetWaveRegister(OPL4_REG_WAV_KEY + 4, 0);
		CHECK(9, OPL4_GetChannelVolume(18 + 5 + 4) == 0);
	}
	OPL4_Mute();
	return 0;
}

u8 Test_OPL4Wave()
{
	if (!OPL4_Initialize(OPL4_MODE_OPL4))
		return SKIPPED;
	u8 size = OPL4_WaveGetMemSize();
	CHECK(1, size >= OPL4_MEMORY_128K);
	MakeSample(0x3C);
	OPL4_WaveLoad(g_Buffer, 0x20, 0x1F80, SAMPLE_SIZE); // The RAM is at 200000h
	OPL4_WaveStartMemAccess();
	OPL4_WaveSetMemAddr(0x20, 0x1F80);
	for (u16 i = 0; i < SAMPLE_SIZE; ++i)
		CHECK(2, Port_Read(P_OPL4_WAV_DATA) == g_Buffer[i]);
	OPL4_WaveEndMemAccess();
	return 0;
}

u8 Test_OPL4Resume()
{
	if (!OPL4_Initialize(OPL4_MODE_OPL4))
		return SKIPPED;
	OPL4_SetWaveRegister(OPL4_REG_WAV_TL + 7, 0x41);
	OPL4_SetPart0Register(OPL4_REG_FBCNT + 2, 0x35);
	OPL4_Mute();
	CHECK(1, OPL4_GetWaveRegister(OPL4_REG_WAV_TL + 7) >= 0xFE);
	CHECK(2, OPL4_GetPart0Register(OPL4_REG_FBCNT + 2) == 0);
	OPL4_Resume();
	CHECK(3, (OPL4_GetWaveRegister(OPL4_REG_WAV_TL + 7) & 0xFE) == 0x40);
	CHECK(4, OPL4_GetPart0Register(OPL4_REG_FBCNT + 2) == 0x35);
	OPL4_Mute();
	return 0;
}

//=============================================================================
// OPNA
//=============================================================================

u8 Test_OPNAChannel()
{
	OPNA_Initialize();
	CHECK(1, OPNA_GetChannelCount() == 16);
	OPNA_SSGSetMixer(0b10111110); // Tone A
	OPNA_SSGSetVolume(OPNA_SSG_CHANNEL_A, 8);
	OPNA_SSGSetVolume(OPNA_SSG_CHANNEL_B, 9);
	CHECK(2, OPNA_GetChannelVolume(0) == 8);
	CHECK(3, OPNA_GetChannelVolume(1) == 0);
	OPNA_SetPart0Register(OPNA_REG_KEY, 0xF5); // FM channel 5
	CHECK(4, OPNA_GetChannelVolume(3 + 4) == 15);
	CHECK(5, OPNA_GetChannelVolume(3 + 1) == 0);
	OPNA_SetPart0Register(OPNA_REG_KEY, 0x05);
	CHECK(6, OPNA_GetChannelVolume(3 + 4) == 0);
	OPNA_RhythmSetKey(1 << OPNA_RHY_HI_HAT);
	CHECK(7, OPNA_GetChannelVolume(9 + OPNA_RHY_HI_HAT) == 15);
	CHECK(8, OPNA_GetChannelVolume(9 + OPNA_RHY_HI_HAT) == 0);
	CHECK(9, OPNA_GetChannelType(2) == CHANNEL_TYPE_TONE);
	CHECK(10, OPNA_GetChannelType(15) == CHANNEL_TYPE_SAMPLE);
	OPNA_Mute();
	return 0;
}

u8 Test_OPNASSG()
{
	if (!OPNA_Detect())
		return SKIPPED;
	OPNA_SSGSetTone(OPNA_SSG_CHANNEL_B, 0x345);
	CHECK(1, OPNA_GetPart0Register(OPNA_REG_SSG_TONE_B_L) == 0x45);
	CHECK(2, OPNA_GetPart0Register(OPNA_REG_SSG_TONE_B_H) == 0x03);
	OPNA_SSGSetVolume(OPNA_SSG_CHANNEL_B, 9);
	OPNA_Mute();
	CHECK(3, OPNA_GetPart0Register(OPNA_REG_SSG_AMP_B) == 0);
	OPNA_Resume();
	CHECK(4, OPNA_GetPart0Register(OPNA_REG_SSG_AMP_B) == 9);
	OPNA_Mute();
	return 0;
}

// Load a sample, then read it
u8 CheckOPNA(u16 addr, u8 seed)
{
	MakeSample(seed);
	OPNA_ADPCMLoad(g_Buffer, addr, SAMPLE_SIZE / 4);

	u16 stop = addr + SAMPLE_SIZE / 4 - 1;
	OPNA_SetPart1Register(OPNA_REG_ADPCM_CTRL1, OPNA_F_ADPCM_RESET);
	OPNA_SetPart1Register(OPNA_REG_ADPCM_CTRL1, OPNA_F_ADPCM_MEM);
	OPNA_SetPart1Register(OPNA_REG_ADPCM_START_L, (u8)addr);
	OPNA_SetPart1Register(OPNA_REG_ADPCM_START_H, (u8)(addr >> 8));
	OPNA_SetPart1Register(OPNA_REG_ADPCM_STOP_L, (u8)stop);
	OPNA_SetPart1Register(OPNA_REG_ADPCM_STOP_H, (u8)(stop >> 8));
	OPNA_GetPart1Register(OPNA_REG_ADPCM_DATA); // Two dummy reads
	OPNA_GetPart1Register(OPNA_REG_ADPCM_DATA);
	for (u16 i = 0; i < SAMPLE_SIZE; ++i)
		if (OPNA_GetPart1Register(OPNA_REG_ADPCM_DATA) != g_Buffer[i])
			return 1;
	OPNA_ADPCMStop();
	return 0;
}

u8 Test_OPNAADPCM()
{
	if (!OPNA_Initialize())
		return SKIPPED;
	CHECK(1, CheckOPNA(0, 0x5A) == 0);
	CHECK(2, CheckOPNA(0x4321, 0xA7) == 0);
	// Play it: the channel is on, then off at the end
	OPNA_ADPCMSetVolume(0x40);
	OPNA_ADPCMSetPan(OPNA_F_L | OPNA_F_R);
	OPNA_ADPCMSetFrequency(32);
	OPNA_ADPCMPlay(0x4321, SAMPLE_SIZE / 4, FALSE);
	CHECK(3, OPNA_GetChannelVolume(15) == 15);
	loop(i, 5) // 512 samples: 16 ms
		Halt();
	CHECK(4, OPNA_GetChannelVolume(15) == 0);
	OPNA_ADPCMPlay(0x4321, SAMPLE_SIZE / 4, TRUE);
	loop(i, 5)
		Halt();
	CHECK(5, OPNA_ADPCMIsPlaying()); // Loop
	OPNA_ADPCMStop();
	CHECK(6, !OPNA_ADPCMIsPlaying());
	OPNA_Mute();
	return 0;
}

const Test g_Tests[] =
{
	{ "SCC channel",  Test_SCCChannel },
	{ "OPLL channel", Test_MusicChannel },
	{ "OPL1 channel", Test_AudioChannel },
	{ "OPL1 ADPCM",   Test_AudioADPCM },
	{ "OPL4 channel", Test_OPL4Channel },
	{ "OPL4 wave",    Test_OPL4Wave },
	{ "OPL4 resume",  Test_OPL4Resume },
	{ "OPNA channel", Test_OPNAChannel },
	{ "OPNA SSG",     Test_OPNASSG },
	{ "OPNA ADPCM",   Test_OPNAADPCM },
};

void main()
{
	RunTests("MSXgl sound tests: chips", g_Tests, numberof(g_Tests));
}
