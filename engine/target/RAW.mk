# RAW: raw binary at CODEADDR (a driver)

TARGETNAME = RAW
LIBCLASS   = bin
CRT0       = crt0_raw
EXT        = bin
# CODEADDR must be given
LINK       = --script=$(BUILD)/layout.mem
ORG        = 
