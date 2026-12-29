# s_lgun: light gun sample

MACHINE      = 2
TARGET       = ROM_48K_ISR
MODULES      = device/lightgun game/menu fsm system bios vdp print input keyboard memory
ISR          = VHBLANK
APPID        = LG
# the keys pushed since the last frame
OPTIONS      = INPUT_KB_UPDATE=TRUE
LIBSRC       = ../../engine/src
