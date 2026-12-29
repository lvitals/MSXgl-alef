# s_vgm: VGM format sample

MACHINE      = 1
TARGET       = ROM_ASCII16
MODULES      = psg scc msx-music msx-audio vgm/vgm_player system bios vdp print input memory
ROMSIZE      = 256
RAWFILES     = 2:content/vgm/psg_ds4_03.vgm 3:content/vgm/psg_goemon_07.vgm 5:content/vgm/psg_metalgear_05.vgm 6:content/vgm/psg_honotori_09.vgm 7:content/vgm/scc_f1spirit_01.vgm 2:content/vgm/mm_undeadline_03.vgm 8:content/vgm/mm_ff_03.vgm 9:content/vgm/ma_xevious_01.vgm 10:content/vgm/ma_proyakyu_10.vgm
APPID        = VG
MAINSEGS     = 1	# bank 1 (0x8000) shows the music segments
UNITY        = 1	# the C one unit: the code repeated across the modules shared
# built for speed it does not fit
OPTIM        = SIZE
# built as one unit with the engine: the engine sources
LIBSRC       = ../../engine/src
