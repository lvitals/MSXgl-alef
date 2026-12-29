# DOS0: auto-boot disk (BOOTDISK.COM)

TARGETNAME = DOS0
LIBCLASS   = dos0
CRT0       = crt0_dos
EXT        = com
LINK       = --script=$(BUILD)/layout.mem
ORG        = 0x0100
DOSISR     = 1
DISK       = dos0
