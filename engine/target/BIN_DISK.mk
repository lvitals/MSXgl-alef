# BIN_DISK: BASIC binary on disk (BLOAD ,R)

TARGETNAME = BIN_DISK
LIBCLASS   = bin
CRT0       = crt0_basic
EXT        = bin
LINK       = --script=$(BUILD)/layout.mem
ORG        = 0x8000
DISK       = bin
