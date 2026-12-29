# DOS2_MAPPER: MSX-DOS 2 program with a ROM mapper emulation

TARGETNAME = DOS2_MAPPER
LIBCLASS   = dos2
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
