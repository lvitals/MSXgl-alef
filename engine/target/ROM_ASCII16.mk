# ROM_ASCII16: ASCII-16 mapped ROM

TARGETNAME = ROM_ASCII16
LIBCLASS   = rom
CRT0       = crt0_rom_mapper
EXT        = rom
LINK       = --script=$(BUILD)/layout.mem
ORG        = 0x4000
RAM        = 0xC000
FILL       = 0x4000
MAPPER     = ROM_ASCII16
SEGS       = 2
BANKS      = 0x4000 0x8000 - - - -
ISRSEG     = -
PAGE0SEG   = 2
SIGNTEXT   = "ROM_AS16"
