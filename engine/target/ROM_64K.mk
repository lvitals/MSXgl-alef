# ROM_64K: 64 KB ROM in pages 0-3

TARGETNAME = ROM_64K
LIBCLASS   = rom
CRT0       = crt0_rom48
EXT        = rom
LINK       = --script=$(BUILD)/layout.mem -Wl,--defsym=g_FirstAddr=0x0000
ORG        = 0x0000
RAM        = 0xC000
FILL       = 0x10000
PAGES      = 0 3
SIGNTEXT   = "ROM_64P0"
