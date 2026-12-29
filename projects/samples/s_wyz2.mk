# s_wyz2: VGM format sample

MACHINE      = 1
SRCS         = $(SAMPLE).c content/wyz/Nayade.asm content/wyz/RA_PSG.asm content/wyz/jinj_med.asm content/wyz/gothic.asm content/wyz/shampoo.asm content/wyz/quezesto.asm
MODULES      = wyz/wyz_player2 psg system bios vdp print input memory
APPID        = W2
