# ROM_ASCII8: ASCII-8 mapped ROM

TARGETNAME = ROM_ASCII8
LIBCLASS   = rom
CRT0       = crt0_rom_mapper
EXT        = rom
LINK       = --script=$(BUILD)/layout.mem
ORG        = 0x4000
RAM        = 0xC000
FILL       = 0x2000
MAPPER     = ROM_ASCII8
SEGS       = 4
BANKS      = 0x4000 0x6000 0x8000 0xA000 - -
ISRSEG     = -
PAGE0SEG   = 4
SIGNTEXT   = "ROM_ASC8"
