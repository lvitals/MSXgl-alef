# s_psg: Real-time clock module sample

MACHINE      = 1
MODULES      = psg $(LIBS)
APPID        = PS
OPTIONS      = PSG_USE_NOTES=TRUE
# the options are compiled into the engine too
LIBSRC       = ../../engine/src
