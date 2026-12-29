# s_game: Game module sample

MACHINE      = 1
MODULES      = game/state game/pawn $(LIBS) $(if $(filter DOS%,$(TARGET)),dos)
APPID        = GM
OPTIONS      = PAWN_USE_DEFAULT_ACTION=TRUE
# the options are compiled into the engine too
LIBSRC       = ../../engine/src
