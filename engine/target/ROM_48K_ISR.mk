# ROM_48K_ISR: 48 KB ROM in pages 0-2, its own ISR

TARGETNAME = ROM_48K_ISR
LIBCLASS   = romisr
CRT0       = crt0_rom48_isr
EXT        = rom
LINK       = --script=$(BUILD)/layout.mem -Wl,--defsym=g_FirstAddr=0x0000
ORG        = 0x0000
RAM        = 0xC000
FILL       = 0xC000
PAGES      = 0 2
SIGNTEXT   = "ROM_48P0"
HASISR     = 1
