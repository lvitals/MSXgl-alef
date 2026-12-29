# ROM_64K_ISR: 64 KB ROM in pages 0-3, its own ISR

TARGETNAME = ROM_64K_ISR
LIBCLASS   = romisr
CRT0       = crt0_rom48_isr
EXT        = rom
LINK       = --script=$(BUILD)/layout.mem -Wl,--defsym=g_FirstAddr=0x0000
ORG        = 0x0000
RAM        = 0xC000
FILL       = 0x10000
PAGES      = 0 3
SIGNTEXT   = "ROM_64P0"
HASISR     = 1
