# s_video: a video made by msximg, played with the double buffer

MACHINE      = 2
TARGET       = ROM_ASCII16
MODULES      = mgv/mgv_player system bios vdp input memory
ROMSIZE      = 128
MAINSEGS     = 1	# bank 1 (0x8000) shows the segments of the video
APPID        = VI
OPTIONS      = MGV_USE_DOUBLE_BUFFER=TRUE MGV_FORMAT_POS_Y=34
LIBSRC       = ../../engine/src

RAWFILES     = 1:$(BUILD)/planet.bin

# The 24 frames are one below the other in the PNG. A video from a movie file:
# ffmpeg -i in.mp4 -vf scale=256:144,fps=10 frames/%04d.png, then
# msximg frames/%04d.png -mode mgv ...
$(BUILD)/layout.mem: $(BUILD)/planet.bin
$(BUILD)/planet.bin: datasrc/img/planet.png s_video.mk $(wildcard $(MSXBIN)msximg)
	$(MSXBIN)msxtool mkdir $(BUILD)
	$(MSXBIN)msximg datasrc/img/planet.png -out $@ -mode mgv -size 256 144 -num 1 24 \
		-pal custom -pal16 -frameskip 7 -double -loop
