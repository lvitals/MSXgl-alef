# ROM_ASCII16X: ASCII16-X mapped ROM

TARGETNAME = ROM_ASCII16X
LIBCLASS   = rom
CRT0       = crt0_rom_mapper
EXT        = rom
LINK       = --script=$(BUILD)/layout.mem
ORG        = 0x4000
RAM        = 0xC000
FILL       = 0x4000
MAPPER     = ROM_ASCII16X
SEGS       = 2
BANKS      = 0x4000 0x8000 - - - -
ISRSEG     = -
PAGE0SEG   = 2
SIGNTEXT   = "ASCII16X"
FORCESIGN  = 1
