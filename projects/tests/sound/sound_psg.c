// Tests of the PSG module with several PSG (see PSG_CHIP). The tests of a PSG
// that is not there are skipped, but the ones of the buffers.
#include "msxgl.h"
#include "psg.h"
#include "../test.h"

#define REG(r)						PSG_DEVICE_REG(dev, r)
#define CHAN(c)						PSG_DEVICE_CHAN(dev, c)

// Send the buffers to the chips
void Send()
{
	#if (PSG_ACCESS == PSG_INDIRECT)
	DisableInterrupt();
	PSG_Apply();
	EnableInterrupt();
	#endif
}

// Read a register from the chip itself
u8 ReadChip(u8 dev, u8 reg)
{
	#if ((PSG_CHIP) & PSG_OPNA)
	if (dev == PSG_OPNA_IDX)
	{
		Port_Write(P_OPNA_ADDR0, reg);
		return Port_Read(P_OPNA_DATA0);
	}
	#endif
	if (dev == PSG_EXTERNAL_IDX)
	{
		Port_Write(P_PSG_EXT_REGS, reg);
		return Port_Read(P_PSG_EXT_STAT);
	}
	Port_Write(P_PSG_REGS, reg);
	return Port_Read(P_PSG_STAT);
}

// The registers of a PSG
u8 CheckDevice(u8 dev)
{
	if (!PSG_DetectDevice(dev))
		return SKIPPED;

	PSG_SetTone(CHAN(PSG_CHANNEL_B), 0x234 + dev);
	PSG_SetVolume(CHAN(PSG_CHANNEL_C), 10 - dev);
	PSG_SetRegister(REG(PSG_REG_NOISE), 0x11 + dev);
	Send();
	CHECK(1, ReadChip(dev, PSG_REG_TONEF_B) == 0x34 + dev);
	CHECK(2, ReadChip(dev, PSG_REG_TONEC_B) == 0x02);
	CHECK(3, ReadChip(dev, PSG_REG_AMP_C) == 10 - dev);
	CHECK(4, ReadChip(dev, PSG_REG_NOISE) == 0x11 + dev);
	CHECK(5, PSG_GetRegister(REG(PSG_REG_AMP_C)) == 10 - dev);
	CHECK(6, PSG_GetTone(CHAN(PSG_CHANNEL_B)) == 0x234 + dev);
	CHECK(7, PSG_GetVolume(CHAN(PSG_CHANNEL_C)) == 10 - dev);
	return 0;
}

u8 Test_Internal() { return CheckDevice(PSG_INTERNAL_IDX); }
u8 Test_External() { return CheckDevice(PSG_EXTERNAL_IDX); }
#if ((PSG_CHIP) & PSG_DARKY)
u8 Test_Darky1() { return CheckDevice(PSG_DARKY_IDX); }
u8 Test_Darky2() { return CheckDevice(PSG_DARKY_IDX + 1); }
#endif
#if ((PSG_CHIP) & PSG_OPNA)
u8 Test_OPNA() { return CheckDevice(PSG_OPNA_IDX); }
#endif

u8 Test_Number()
{
	CHECK(1, PSG_GetDeviceNum() == PSG_DEVICE_NUM);
	CHECK(2, PSG_GetPresentChips() & PSG_INTERNAL);
	CHECK(3, !(PSG_GetPresentChips() & ~(PSG_CHIP)));
	CHECK(4, PSG_DetectDevice(PSG_EXTERNAL_IDX) == ((PSG_GetPresentChips() & PSG_EXTERNAL) != 0));
	CHECK(5, PSG_GetChannelCount() == 3 * PSG_DEVICE_NUM);
	CHECK(6, PSG_GetChannelType(0) == CHANNEL_TYPE_TONE);
	return 0;
}

// The detection keeps the register it uses
u8 Test_DetectKeep()
{
	loop(dev, PSG_DEVICE_NUM)
	{
		if (!PSG_DetectDevice(dev))
			continue;
		PSG_SetRegister(REG(PSG_REG_TONE_A), 0x77);
		Send();
		PSG_DetectDevice(dev);
		CHECK(1 + dev, PSG_GetRegister(REG(PSG_REG_TONE_A)) == 0x77);
	}
	return 0;
}

// Mixer of each PSG on its own
u8 Test_Mixer()
{
	loop(dev, PSG_DEVICE_NUM)
	{
		if (!PSG_DetectDevice(dev))
			continue;
		PSG_SetRegister(REG(PSG_REG_MIXER), 0xBF);
		PSG_EnableTone(CHAN(PSG_CHANNEL_B), TRUE);
		CHECK(1 + dev * 8, (PSG_GetRegister(REG(PSG_REG_MIXER)) & 0x3F) == 0x3D);
		PSG_EnableNoise(CHAN(PSG_CHANNEL_C), TRUE);
		CHECK(2 + dev * 8, (PSG_GetRegister(REG(PSG_REG_MIXER)) & 0x3F) == 0x1D);
		PSG_EnableTone(CHAN(PSG_CHANNEL_B), FALSE);
		CHECK(3 + dev * 8, (PSG_GetRegister(REG(PSG_REG_MIXER)) & 0x3F) == 0x1F);
		PSG_EnableEnvelope(CHAN(PSG_CHANNEL_A), TRUE);
		CHECK(4 + dev * 8, PSG_GetRegister(REG(PSG_REG_AMP_A)) & PSG_F_ENV);
		PSG_EnableEnvelope(CHAN(PSG_CHANNEL_A), FALSE);
		CHECK(5 + dev * 8, !(PSG_GetRegister(REG(PSG_REG_AMP_A)) & PSG_F_ENV));
		Send();
		CHECK(6 + dev * 8, (ReadChip(dev, PSG_REG_MIXER) & 0x3F) == 0x1F || (dev >= PSG_DARKY_IDX && dev < PSG_DARKY_IDX + PSG_DARKY_NUM));
	}
	// The I/O ports of the internal PSG: A as input, B as output
	Port_Write(P_PSG_REGS, PSG_REG_MIXER);
	CHECK(7, (Port_Read(P_PSG_STAT) & 0xC0) == 0x80);
	return 0;
}

u8 Test_MuteResume()
{
	loop(dev, PSG_DEVICE_NUM)
		loop(c, 3)
			PSG_SetVolume(CHAN(c), 1 + dev + c);
	PSG_Mute();
	loop(dev, PSG_DEVICE_NUM)
		if (PSG_DetectDevice(dev))
			loop(c, 3)
				CHECK(1 + dev, PSG_GetRegister(REG(PSG_REG_AMP_A + c)) == 0);
	PSG_Resume();
	loop(dev, PSG_DEVICE_NUM)
		if (PSG_DetectDevice(dev))
			loop(c, 3)
				CHECK(11 + dev, PSG_GetRegister(REG(PSG_REG_AMP_A + c)) == 1 + dev + c);
	PSG_Mute();
	return 0;
}

u8 Test_Channel()
{
	loop(dev, PSG_DEVICE_NUM)
	{
		if (!PSG_DetectDevice(dev))
			continue;
		u8 c = dev * 3;
		PSG_SetRegister(REG(PSG_REG_MIXER), 0xBF & ~(PSG_F_TA | PSG_F_NB));
		PSG_SetVolume(CHAN(PSG_CHANNEL_A), 7);
		PSG_SetVolume(CHAN(PSG_CHANNEL_B), 9);
		PSG_SetVolume(CHAN(PSG_CHANNEL_C), 11);
		CHECK(1 + dev * 8, PSG_GetChannelVolume(c + 0) == 7);
		CHECK(2 + dev * 8, PSG_GetChannelVolume(c + 1) == 9);
		CHECK(3 + dev * 8, PSG_GetChannelVolume(c + 2) == 0); // No tone, no noise
		PSG_SetRegister(REG(PSG_REG_AMP_A), PSG_F_ENV);
		CHECK(4 + dev * 8, PSG_GetChannelVolume(c + 0) == 15);
	}
	PSG_Mute();
	return 0;
}

#if (PSG_ACCESS == PSG_INDIRECT)
// The buffers are the ones of their PSG, chip or not
u8 Test_Buffers()
{
	loop(dev, PSG_DEVICE_NUM)
		PSG_SetRegister(REG(PSG_REG_ENVF), 0x40 + dev);
	CHECK(1, (u8)g_PSG_Regs.Envelope == 0x40);
	CHECK(2, (u8)g_PSG2_Regs.Envelope == 0x41);
	#if (PSG_DEVICE_NUM > 4)
	CHECK(3, (u8)g_PSG3_Regs.Envelope == 0x42);
	CHECK(4, (u8)g_PSG4_Regs.Envelope == 0x43);
	CHECK(5, (u8)g_PSG5_Regs.Envelope == 0x44);
	#endif
	return 0;
}

// R#13 is sent once
u8 Test_Shape()
{
	PSG_SetRegister(PSG_DEVICE_REG(0, PSG_REG_SHAPE), 0x0A);
	PSG_SetRegister(PSG_DEVICE_REG(1, PSG_REG_SHAPE), 0x0C);
	Send();
	CHECK(1, ReadChip(0, PSG_REG_SHAPE) == 0x0A);
	CHECK(2, g_PSG_Regs.Shape & 0x80);
	CHECK(3, g_PSG2_Regs.Shape & 0x80);
	if (PSG_DetectDevice(PSG_EXTERNAL_IDX))
		CHECK(4, ReadChip(PSG_EXTERNAL_IDX, PSG_REG_SHAPE) == 0x0C);
	Port_Write(P_PSG_REGS, PSG_REG_SHAPE);
	Port_Write(P_PSG_DATA, 0x03);
	Send();
	CHECK(5, ReadChip(0, PSG_REG_SHAPE) == 0x03);
	return 0;
}
#endif

const Test g_Tests[] =
{
	{ "Internal",     Test_Internal },
	{ "External",     Test_External },
#if ((PSG_CHIP) & PSG_DARKY)
	{ "Darky 1",      Test_Darky1 },
	{ "Darky 2",      Test_Darky2 },
#endif
#if ((PSG_CHIP) & PSG_OPNA)
	{ "OPNA",         Test_OPNA },
#endif
	{ "Number",       Test_Number },
	{ "Detect keep",  Test_DetectKeep },
	{ "Mixer",        Test_Mixer },
	{ "Mute/Resume",  Test_MuteResume },
	{ "Channel",      Test_Channel },
#if (PSG_ACCESS == PSG_INDIRECT)
	{ "Buffers",      Test_Buffers },
	{ "Shape",        Test_Shape },
#endif
};

void main()
{
	PSG_Initialize();
	RunTests("MSXgl sound tests: PSG", g_Tests, numberof(g_Tests));
}
