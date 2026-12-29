# s_arkos: Arkos Tracker II sample

MACHINE      = 1
TARGET       = ROM_ASCII8
MODULES      = arkos/akg_player arkos/akm_player arkos/aky_player arkos/aky_6ch_player arkos/aky_darky_player $(LIBS)
SEGMENTS     = segment/s_arkos
ROMSIZE      = 256
APPID        = AK
MAINSEGS     = 3	# bank 3 (0xA000) shows the music segments
