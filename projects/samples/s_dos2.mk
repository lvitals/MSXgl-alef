# s_dos2: MSX-DOS sample

MACHINE      = 2
TARGET       = DOS2
MODULES      = dos dos_mapper string $(LIBS)
DOSARGS      = 1
DISKFILES    = content/img/IMAGE01.SC5 content/img/IMAGE04.SC5 content/img/PALETTE.SC5 content/sample.drv
APPID        = D2
