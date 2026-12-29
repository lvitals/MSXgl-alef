# ROM_NEO16: NEO-16 mapped ROM

TARGETNAME = ROM_NEO16
LIBCLASS   = romisr
CRT0       = crt0_rom_neo
EXT        = rom
LINK       = --script=$(BUILD)/layout.mem
ORG        = 0x4000
RAM        = 0xC000
FILL       = 0x4000
MAPPER     = ROM_NEO16
SEGS       = 2
BANKS      = 0x0000 0x4000 0x8000 - - -
ISRSEG     = 2
PAGE0SEG   = 3
SIGNTEXT   = "ROM_NE16"
FORCESIGN  = 1
HASISR     = 1
