# DOS2: MSX-DOS 2 program

TARGETNAME = DOS2
LIBCLASS   = dos2
CRT0       = crt0_dos
EXT        = com
LINK       = --script=$(BUILD)/layout.mem
ORG        = 0x0100
DISK       = dos2
