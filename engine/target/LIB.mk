# LIB: static library of the project's sources, lib<NAME>.a
#
# LIBFOR is a program format of the programs that will use it (the sources see
# its TARGET). The engine modules are not in the library: the program that
# links it (ADDLIBS) has them in its own MODULES.

LIBFOR    ?= ROM_32K
TARGETNAME = $(LIBFOR)
LIBCLASS   =
CRT0       = crt0_raw
EXT        = a
ORG        =
