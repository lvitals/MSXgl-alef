# BIN_TAPE: BASIC binary on tape

TARGETNAME = BIN_TAPE
LIBCLASS   = bin
CRT0       = crt0_basic
EXT        = bin
LINK       = --script=$(BUILD)/layout.mem
ORG        = 0x8000
