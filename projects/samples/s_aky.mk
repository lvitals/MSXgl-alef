# s_aky: Arkos Tracker AKY replayers with sound effects

MACHINE      = 1
TARGET       = ROM_ASCII8
MODULES      = arkos/aky_player arkos/aky_6ch_player arkos/aky_darky_player arkos/aky_9ch_player arkos/aky_12ch_player $(LIBS)
SEGMENTS     = segment/s_arkos
ROMSIZE      = 256
APPID        = AY
MAINSEGS     = 3	# bank 3 (0xA000) shows the music segments
OPTIONS      = AKY_USE_SFX=TRUE
# the options are compiled into the engine too
LIBSRC       = ../../engine/src
