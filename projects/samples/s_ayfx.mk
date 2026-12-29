# s_ayfx: ayFX replayer sample

MODULES      = pt3/pt3_player ayfx/ayfx_player $(LIBS)
APPID        = FX
# it fits only with the engine built for size too: the engine from its
# sources
OPTIM        = SIZE
LIBSRC       = ../../engine/src
