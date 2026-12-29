# s_lvgm: VGM format sample

MACHINE      = 1
TARGET       = DOS2
MODULES      = psg scc msx-music msx-audio audio/opl4 audio/opna vgm/lvgm_player dos dos_mapper system bios vdp print input memory
DISKFILES    = content/lvgm/ds4.lvm content/lvgm/galious.lvm content/lvgm/goemon.lvm content/lvgm/mg.lvm content/lvgm/honotori.lvm content/lvgm/penguin.lvm content/lvgm/yureikun.lvm content/lvgm/ff.lvm content/lvgm/laydock2.lvm content/lvgm/undeadli.lvm content/lvgm/f1spirit.lvm content/lvgm/salamand.lvm content/lvgm/manbow.lvm content/lvgm/mg2.lvm content/lvgm/proyakyu.lvm content/lvgm/xevious.lvm content/lvgm/beholder.lvm content/lvgm/sonyc.lvm content/lvgm/konamic.lvm content/lvgm/valis2.lvm
APPID        = LV
OPTIONS      = MSXAUDIO_USE_ADPCM=TRUE LVGM_USE_OPL4=TRUE LVGM_USE_OPNA=TRUE
# the options are compiled into the engine too
LIBSRC       = ../../engine/src
