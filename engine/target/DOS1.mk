# DOS1: MSX-DOS 1 program

TARGETNAME = DOS1
LIBCLASS   = dos1
CRT0       = crt0_dos
EXT        = com
LINK       = --script=$(BUILD)/layout.mem
ORG        = 0x0100
DISK       = dos1
