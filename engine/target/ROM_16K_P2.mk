# ROM_16K_P2: 16 KB ROM in page 2

TARGETNAME = ROM_16K_P2
LIBCLASS   = rom
CRT0       = crt0_rom16
EXT        = rom
LINK       = --script=$(BUILD)/layout.mem
ORG        = 0x8000
RAM        = 0xC000
FILL       = 0x4000
PAGES      = 2 2
SIGNTEXT   = "ROM_16P2"
