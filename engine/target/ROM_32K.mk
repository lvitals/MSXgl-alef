# ROM_32K: 32 KB ROM in pages 1-2

TARGETNAME = ROM_32K
LIBCLASS   = rom
CRT0       = crt0_rom32
EXT        = rom
LINK       = --script=$(BUILD)/layout.mem
ORG        = 0x4000
RAM        = 0xC000
FILL       = 0x8000
PAGES      = 1 2
SIGNTEXT   = "ROM_32P1"
