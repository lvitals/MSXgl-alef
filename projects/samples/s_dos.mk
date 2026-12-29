# s_dos: MSX-DOS sample

MACHINE      = 2P
TARGET       = DOS1
MODULES      = dos string tool/reg $(LIBS)
DOSARGS      = 1
DISKFILES    = content/img/IMAGE01.SC5 content/img/IMAGE01.SC8 content/img/IMAGE01.S12 content/img/IMAGE04.SC5 content/img/IMAGE04.SC8 content/img/IMAGE04.S12 content/img/PALETTE.SC5 content/img/PALETTE.SC8 content/img/PALETTE.S12
DISKSIZE     = 720K
APPID        = DO
