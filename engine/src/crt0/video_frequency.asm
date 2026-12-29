; Per-program video-frequency policy. This object is linked before the single
; prebuilt MSXgl library, so AUTO/50HZ/60HZ do not require library variants.

#ifndef VIDEO_FREQ_VALUE
#define VIDEO_FREQ_VALUE 0
#endif

	.rodata
	.globl	g_VideoFrequencyConfig
g_VideoFrequencyConfig:
	.db	VIDEO_FREQ_VALUE

	.data
	.globl	g_VideoFrequency
g_VideoFrequency:
	.db	0xFF
