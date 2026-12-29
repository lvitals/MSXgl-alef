# s_vgmfm: VGM format sample, for the Moonsound and Makoto cartridges

MACHINE      = 1
TARGET       = ROM_ASCII16
MODULES      = psg audio/opl4 audio/opna vgm/vgm_player system bios vdp print input memory
ROMSIZE      = 128
RAWFILES     = 2:content/vgm/opl2_monkeyisland_11.vgm 3:content/vgm/opl3_heretic_01.vgm 4:content/vgm/opl4_sonyc_05.vgm 5:content/vgm/opn_konamic_31.vgm 6:content/vgm/opna_valis2_23.vgm
APPID        = VF
MAINSEGS     = 1	# bank 1 (0x8000) shows the music segments
UNITY        = 1	# the C one unit: the code repeated across the modules shared
# built for speed it does not fit
OPTIM        = SIZE
# the last ones make room: the code has 16 KB
OPTIONS      = VGM_USE_OPL4=TRUE VGM_USE_OPNA=TRUE VGM_USE_SCC=FALSE VGM_USE_MSXMUSIC=FALSE VGM_USE_MSXAUDIO=FALSE \
	PSG_USE_EXTRA=FALSE PRINT_USE_VALIDATOR=FALSE BIOS_USE_SUBROM=FALSE BIOS_USE_DISKROM=FALSE \
	VDP_USE_MODE_G2=FALSE VDP_USE_MODE_MC=FALSE MEM_USE_DYNAMIC=FALSE BIOS_USE_PSG=FALSE
# built as one unit with the engine: the engine sources
LIBSRC       = ../../engine/src
