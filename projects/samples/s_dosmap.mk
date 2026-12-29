# s_dosmap: ROM mapper emulator for MSX-DOS 2

MACHINE      = 1
TARGET       = DOS2_MAPPER
MODULES      = dos dos_mapper psg scc msx-music msx-audio vgm/vgm_player system bios vdp print input memory
SEGMENTS     = segment/s_vgm
ROMSIZE      = 256
APPID        = DM
