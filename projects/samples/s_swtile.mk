# s_swtile: Software tiles module sample

MODULES      = tile debug game/pawn string $(LIBS)
APPID        = ST
# it fits only with the engine built for size too: the engine from its
# sources
OPTIM        = SIZE
LIBSRC       = ../../engine/src
