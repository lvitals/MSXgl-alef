# s_onet: Hello world sample

MACHINE      = 1
TARGET       = ROM_16K_P2
MODULES      = network/obsonet $(LIBS)
DELAYBOOT    = 1
APPID        = ON
# built for speed it does not fit
OPTIM        = SIZE
