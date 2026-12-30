# s_cine: a cinematic with text, sprites, music and a video

MACHINE      = 2
TARGET       = ROM_ASCII8
MODULES      = mgc/mgc_player mgv/mgv_player localize vgm/lvgm_player psg system bios vdp print input memory
ROMSIZE      = 128
MAINSEGS     = 3	# the program: 24 KB; bank 3 (0xA000) shows the segments of the data
OPTIM        = SIZE
APPID        = CN
# only what the cinematic uses: its player needs the text, the unpackers...
OPTIONS      = MGC_COMPRESS=MGC_COMPRESS_NONE PRINT_USE_FRAME=TRUE PRINT_USE_VRAM=FALSE PRINT_USE_SPRITE=FALSE \
	PRINT_USE_FX_SHADOW=FALSE PRINT_USE_FX_OUTLINE=FALSE PRINT_USE_GRAPH=FALSE PRINT_USE_FORMAT=FALSE \
	PRINT_USE_VALIDATOR=FALSE PRINT_USE_32B=FALSE \
	LVGM_USE_MSXMUSIC=FALSE LVGM_USE_MSXAUDIO=FALSE LVGM_USE_SCC=FALSE
LIBSRC       = ../../engine/src

RAWFILES     = 3:$(BUILD)/planet.bin 13:content/lvgm/goemon.lvm

# The color 15 is not in the palette of the video (0 to 14): it is for the text
$(BUILD)/layout.mem: $(BUILD)/planet.bin
$(BUILD)/planet.bin: datasrc/img/planet.png s_cine.mk $(wildcard $(MSXBIN)msximg)
	$(MSXBIN)msxtool mkdir $(BUILD)
	$(MSXBIN)msximg datasrc/img/planet.png -out $@ -mode mgv -size 256 144 -num 1 24 \
		-pal custom -pal16 -palcount 14 -frameskip 7 -seg 8K
