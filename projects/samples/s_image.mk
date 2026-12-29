# s_image: images made by msximg from PNG files, for several screen modes

MACHINE      = 2P
TARGET       = ROM_ASCII16
MODULES      = compress/zx0 system bios vdp print input memory
ROMSIZE      = 128
MAINSEGS     = 1	# bank 1 (0x8000) shows the segments of the images
APPID        = IM
OPTIONS      = VDP_USE_MSX1_PALETTE=TRUE
LIBSRC       = ../../engine/src

# The files of the images, made in the build folder, and their segments
GM2_FILES    = $(patsubst %,$(BUILD)/gm2_%.bin,Names Patterns0 Patterns1 Patterns2 Colors0 Colors1 Colors2)
GM2I_FILES   = $(patsubst %,$(BUILD)/gm2i_%.bin,Names pattern1 color1 pattern2 color2)
MC_FILES     = $(patsubst %,$(BUILD)/mc_%.bin,Names Patterns)
SC5_FILES    = $(BUILD)/sc5.bin $(BUILD)/sc5_palette.bin
SC12_FILES   = $(BUILD)/sc12_0.bin $(BUILD)/sc12_1.bin
RAWFILES     = $(GM2_FILES:%=1:%) $(MC_FILES:%=1:%) $(GM2I_FILES:%=2:%) $(SC5_FILES:%=3:%) \
	4:$(BUILD)/sc12_0.bin 5:$(BUILD)/sc12_1.bin

# msximg writes all the files of an image: the layout of the ROM needs them.
# -split cuts the data of SCREEN 12 into parts of 4 KB at most once packed (a
# larger image needs it for the 16 KB of a segment); -tabdef writes sc12_def.h
IMAGES       = $(BUILD)/gm2.txt $(BUILD)/gm2i.txt $(BUILD)/mc.txt $(BUILD)/sc5.txt $(BUILD)/sc12.txt
$(BUILD)/layout.mem: $(IMAGES)
$(BUILD)/gm2.txt:  datasrc/img/city.png
$(BUILD)/gm2i.txt $(BUILD)/mc.txt $(BUILD)/sc5.txt $(BUILD)/sc12.txt: datasrc/img/sunset.png
IMG_gm2      = -mode sc2 -pos 0 320 -size 256 192 -tiles3banks
IMG_gm2i     = -mode gm2i -size 256 192
IMG_mc       = -mode sc3 -size 256 192
IMG_sc5      = -mode sc5 -pal custom -pal16
IMG_sc12     = -mode sc12 -split 4K -tabdef
$(IMAGES): $(BUILD)/%.txt: s_image.mk $(wildcard $(MSXBIN)msximg)
	$(MSXBIN)msxtool mkdir $(BUILD)
	$(MSXBIN)msximg $(filter %.png,$^) -out $(BUILD)/$*.bin -name $* $(IMG_$*) -compress zx0 > $@.tmp
	mv $@.tmp $@
