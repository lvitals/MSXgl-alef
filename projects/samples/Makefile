# Samples: one program per s_<name>.c, its options in s_<name>.mk, each in
# build/<name>
#
#   make                                   all of them, and s_game in
#                                          the other program formats
#   make s_game                            one sample
#   make SAMPLE=s_game TARGET=DOS1 BUILD=build/s_game_DOS1 all
#                                          one in another format
#   make content                           the image data of content/
#                                          from datasrc (msximg)
#   make clean

SAMPLES = s_aky s_arkos s_ayfx s_bios s_cine s_clock s_crypt s_dos s_dos0 s_dos2 s_dosmap \
	s_draw s_drv s_game s_gm3 s_hello s_image s_jmega s_joystk s_keybrd s_lgun s_loc \
	s_lpt s_lvgm s_mapper s_math s_menu s_mouse s_ndp s_neomap s_ntap s_onet \
	s_pac s_paddle s_pcmenc s_pcmplay s_print s_psg s_pt3 s_qrcode s_qrtiny \
	s_save s_scroll s_sm1 s_sprite s_sprtfx s_swsprt s_swtile s_sys s_text \
	s_trilo s_usr s_v9990 s_vdpcmd s_vgm s_vgmfm s_video s_wavegm s_wyz s_wyz2 s_zip

# every sample, then the ones that failed
samples:
	@failed=; \
	for s in $(SAMPLES); do $(MAKE) SAMPLE=$$s all || failed="$$failed $$s"; done; \
	for t in BIN_DISK BIN_TAPE DOS0 DOS1 DOS2; do \
		$(MAKE) SAMPLE=s_game TARGET=$$t BUILD=build/s_game_$$t all || \
			failed="$$failed s_game($$t)"; \
	done; \
	if [ -n "$$failed" ]; then echo "not built:$$failed"; exit 1; fi

# one sample
$(SAMPLES):
	$(MAKE) SAMPLE=$@ all

SAMPLE       = s_hello
LIBS         = system bios vdp print input memory math draw

NAME         = $(SAMPLE)
BUILD        = build/$(SAMPLE)
SRCS         = $(SAMPLE).c
MODULES      = $(LIBS)
MACHINE      = 2
TARGET       = ROM_32K
CHECKVERSION = 1
ROMSIGN      = 1
APPSIGN      = 1
APPCOMPANY   = GL
APPID        = XX

# the SDK of this tree (make in MSXgl-alef builds it)
MSXGL        ?= ../../build/msxgl
MSXBIN       ?= ../../build/msxgl/bin/

include $(SAMPLE).mk
include $(MSXGL)/msxgl.mk

# the options of the sample are in its .mk
$(PROG) $(BUILD)/libmsxgl.a $(BUILD)/layout.mem $(BUILD)/crt0.o: $(SAMPLE).mk

# The image data, from datasrc/img (content/data_bmp_2b.h, made with a
# generated palette, and content/data_bg_gm2i.h, whose image is not in
# datasrc, are kept as they are)
IMG     = cd datasrc && $(MSXBIN:../%=../../%)msximg img/data.png -nodate
IMGDEPS = datasrc/img/data.png datasrc/gk.txt
.PHONY: content
content: content/data_bmp_8b.h content/data_bmp_4b.h content/data_sprt_8.h \
	content/data_sprt_16.h content/data_sprt_16or.h content/data_sprt_16il.h \
	content/data_sprt_layer.h content/data_sprt_ball.h content/data_bg.h
content/data_bmp_8b.h: $(IMGDEPS)
	$(IMG) -copy gk.txt -out ../$@ -pos 16 16 -size 16 16 -num 6 1 -name g_DataBmp8b -trans 0xFF00FF -bpc 8
content/data_bmp_4b.h: $(IMGDEPS)
	$(IMG) -copy gk.txt -out ../$@ -pos 16 16 -size 16 16 -num 6 1 -name g_DataBmp4b -trans 0xFF00FF -bpc 4 -pal msx1
content/data_sprt_8.h: $(IMGDEPS)
	$(IMG) -copy gk.txt -out ../$@ -pos 0 144 -size 8 8 -num 32 3 -name g_DataSprt8 -trans 0xFF00FF -bpc 1
content/data_sprt_16.h: $(IMGDEPS)
	$(IMG) -copy gk.txt -out ../$@ -pos 0 80 -size 8 8 -num 12 4 -name g_DataSprt16 -trans 0xFF00FF -bpc 1
content/data_sprt_16or.h: $(IMGDEPS)
	$(IMG) -copy gk.txt -out ../$@ -pos 128 80 -size 8 8 -num 12 4 -name g_DataSprt16or -trans 0xFF00FF -bpc 1
content/data_sprt_16il.h: $(IMGDEPS)
	$(IMG) -copy gk.txt -out ../$@ -pos 0 160 -size 8 8 -num 12 8 -name g_DataSprt16il -trans 0xFF00FF -bpc 1
content/data_sprt_layer.h: $(IMGDEPS)
	$(IMG) -copy gk.txt -out ../$@ -pos 0 128 -size 16 16 -num 13 1 -name g_DataSprtLayer -mode sprt \
		-l i16 0 0 1 1 0x311433 \
		-l i16 0 0 1 1 0xFDF3F1 0xBAD6D2 0x7A9CAB \
		-l i16 0 0 1 1 0xEB8929 0xC0524B \
		-l i16 0 0 1 1 0x311433 0xBAD6D2 0x7A9CAB 0xC0524B
content/data_sprt_ball.h: $(IMGDEPS)
	$(IMG) -copy gk.txt -out ../$@ -pos 192 160 -size 16 16 -num 3 1 -name g_DataSprtBall -mode sprt \
		-l i16 0 0 1 1 0xCCC35E 0xDED087 \
		-l i16 0 0 1 1 0xCCC35E
content/data_bg.h: $(IMGDEPS)
	$(IMG) -out ../$@ -pos 128 160 -size 8 8 -num 8 3 -name g_DataBackground -mode sprt -l i8 0 0 1 1 0xFFFDFF
