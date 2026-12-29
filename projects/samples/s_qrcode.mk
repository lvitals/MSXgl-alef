# s_qrcode: Hello world sample

MACHINE      = 2
MODULES      = tool/qrcode $(LIBS)
APPID        = QR
# it fits only with the engine built for size too: the engine from its
# sources
OPTIM        = SIZE
LIBSRC       = ../../engine/src
