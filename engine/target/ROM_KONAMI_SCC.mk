# ROM_KONAMI_SCC: Konami SCC mapped ROM

TARGETNAME = ROM_KONAMI_SCC
LIBCLASS   = rom
CRT0       = crt0_rom_mapper
EXT        = rom
LINK       = --script=$(BUILD)/layout.mem
ORG        = 0x4000
RAM        = 0xC000
FILL       = 0x2000
MAPPER     = ROM_KONAMI_SCC
SEGS       = 4
BANKS      = 0x4000 0x6000 0x8000 0xA000 - -
ISRSEG     = -
PAGE0SEG   = 4
SIGNTEXT   = "ROM_KON5"
