# ROM_16K: 16 KB ROM in page 1

TARGETNAME = ROM_16K
LIBCLASS   = rom
CRT0       = crt0_rom16
EXT        = rom
LINK       = --script=$(BUILD)/layout.mem
ORG        = 0x4000
RAM        = 0x8000
FILL       = 0x4000
PAGES      = 1 1
SIGNTEXT   = "ROM_16P1"
