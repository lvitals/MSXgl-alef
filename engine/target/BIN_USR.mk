# BIN_USR: BASIC USR driver

TARGETNAME = BIN_USR
LIBCLASS   = bin
CRT0       = crt0_basic_usr
EXT        = bin
LINK       = --script=$(BUILD)/layout.mem
ORG        = 0xC000
DISK       = usr
