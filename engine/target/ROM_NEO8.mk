# ROM_NEO8: NEO-8 mapped ROM

TARGETNAME = ROM_NEO8
LIBCLASS   = romisr
CRT0       = crt0_rom_neo
EXT        = rom
LINK       = --script=$(BUILD)/layout.mem
ORG        = 0x4000
RAM        = 0xC000
FILL       = 0x2000
MAPPER     = ROM_NEO8
SEGS       = 4
BANKS      = 0x0000 0x2000 0x4000 0x6000 0x8000 0xA000
ISRSEG     = 4
PAGE0SEG   = 6
SIGNTEXT   = "ROM_NEO8"
FORCESIGN  = 1
HASISR     = 1
