# MSXgl-alef: the MSXgl SDK for alefc, and the projects built with it
#
#   make                  the SDK in build/msxgl: the tools and the
#                         libraries (make -j: the libraries in parallel)
#   make projects         template, template_msx2, targets, samples and tests,
#                         with that SDK (each also builds alone: make in its
#                         directory)
#   make install          the SDK into PREFIX/lib/msxgl, its tools into
#                         PREFIX/bin: PREFIX is where the alefc in use is
#                         installed (alefc --print-prefix); DESTDIR for
#                         staging
#   make uninstall
#   make clean            the SDK and the builds of the projects
#
# The SDK: the engine headers (include/), the options of the library
# (config/msxgl_config.h, every machine), the libraries of each machine
# (lib/<machine>/: the common one, one per program class, the modules of
# their own; see engine/lib.mk), the crt0 sources (crt0/), the
# program formats (target/), the rules of a project (msxgl.mk), the MSX-DOS
# files (dos/), the project templates (templates/) and the tools (bin/:
# msxtool, msxdsk, msximg, msxloc, msxzip, built by alefc for this computer).
#
# Only make, alefc and the shell's own commands are used; the file work is
# done by msxtool.
#
# The machines of the libraries: the ones with the same engine code share
# them (2K the ones of 2; 22P, TR, 0, 2PP, TRP and 3 the ones of 2P). The
# program classes: the formats with the same engine code (rom, romisr: a
# ROM with its ISR in page 0, bin: BASIC and RAW, dos0, dos1, dos2).

ALEFC   = alefc
PREFIX != $(ALEFC) --print-prefix
DESTDIR =
SDK     = build/msxgl
TOOLS   = $(SDK)/bin/msxtool $(SDK)/bin/msxdsk $(SDK)/bin/msximg $(SDK)/bin/msxloc $(SDK)/bin/msxzip

# msxtool for the build itself, made beside its source: the one directory
# that is there before anything can make one
MSXTOOL = tools/msxtool/msxtool

all: sdk

projects: sdk
	cd projects/template && $(MAKE) ALEFC=$(ALEFC) MSXGL=../../$(SDK) MSXBIN=../../$(SDK)/bin/
	cd projects/template_msx2 && $(MAKE) ALEFC=$(ALEFC) MSXGL=../../$(SDK) MSXBIN=../../$(SDK)/bin/
	cd projects/targets && $(MAKE) ALEFC=$(ALEFC) MSXGL=../../$(SDK) MSXBIN=../../$(SDK)/bin/
	cd projects/samples && $(MAKE) ALEFC=$(ALEFC) MSXGL=../../$(SDK) MSXBIN=../../$(SDK)/bin/
	cd projects/tests/video_frequency && $(MAKE) ALEFC=$(ALEFC) MSXGL=../../../$(SDK) MSXBIN=../../../$(SDK)/bin/
	cd projects/tests/regression && $(MAKE) ALEFC=$(ALEFC) MSXGL=../../../$(SDK) MSXBIN=../../../$(SDK)/bin/
	cd projects/tests/features && $(MAKE) ALEFC=$(ALEFC) MSXGL=../../../$(SDK) MSXBIN=../../../$(SDK)/bin/
	cd projects/tests/compress && $(MAKE) ALEFC=$(ALEFC) MSXGL=../../../$(SDK) MSXBIN=../../../$(SDK)/bin/
	cd projects/tests/mapper && $(MAKE) ALEFC=$(ALEFC) MSXGL=../../../$(SDK) MSXBIN=../../../$(SDK)/bin/
	cd projects/tests/sound && $(MAKE) ALEFC=$(ALEFC) MSXGL=../../../$(SDK) MSXBIN=../../../$(SDK)/bin/
	cd projects/tests/device && $(MAKE) ALEFC=$(ALEFC) MSXGL=../../../$(SDK) MSXBIN=../../../$(SDK)/bin/
	cd projects/tests/library && $(MAKE) ALEFC=$(ALEFC) MSXGL=../../../$(SDK) MSXBIN=../../../$(SDK)/bin/
	cd projects/tests/movie && $(MAKE) ALEFC=$(ALEFC) MSXGL=../../../$(SDK) MSXBIN=../../../$(SDK)/bin/
	cd projects/tests/jsx && $(MAKE) ALEFC=$(ALEFC) MSXGL=../../../$(SDK) MSXBIN=../../../$(SDK)/bin/
	cd projects/tests/dos && $(MAKE) ALEFC=$(ALEFC) MSXGL=../../../$(SDK) MSXBIN=../../../$(SDK)/bin/

sdk: files libs

# everything of the SDK but the libraries
files: $(TOOLS)
	$(MSXTOOL) rm $(SDK)/include $(SDK)/config $(SDK)/crt0 $(SDK)/target $(SDK)/dos $(SDK)/templates $(SDK)/msxgl.mk
	$(MSXTOOL) mkdir $(SDK)/include $(SDK)/config $(SDK)/crt0 $(SDK)/target $(SDK)/dos $(SDK)/templates
	$(MSXTOOL) cp -x .h engine/src/* $(SDK)/include
	$(MSXTOOL) cp engine/content/* $(SDK)/include
	$(MSXTOOL) cp engine/config/msxgl_config.h $(SDK)/config
	$(MSXTOOL) cp engine/src/crt0/*.asm $(SDK)/crt0
	$(MSXTOOL) cp engine/target/*.mk $(SDK)/target
	$(MSXTOOL) cp engine/msxgl.mk $(SDK)/msxgl.mk
	$(MSXTOOL) cp tools/dos/* $(SDK)/dos
	for p in template template_msx2; do \
		$(MSXTOOL) mkdir $(SDK)/templates/$$p || exit 1; \
		for f in projects/$$p/*; do \
			[ "$$f" = projects/$$p/build ] || $(MSXTOOL) cp "$$f" $(SDK)/templates/$$p || exit 1; \
		done; \
	done

# the libraries: one target per machine (make -j builds them together)
libs: lib-1 lib-12 lib-2 lib-122P lib-2P
lib-1 lib-12 lib-2 lib-122P lib-2P: $(MSXTOOL)
	@m=$@; m=$${m#lib-}; \
	$(MAKE) -f engine/lib.mk ALEFC=$(ALEFC) MSXTOOL=$(MSXTOOL) MACHINE=$$m \
		OUT=$(SDK)/lib/$$m OBJ=build/obj/$$m

# the tools, for this computer
$(MSXTOOL): tools/msxtool/msxtool.c
	$(ALEFC) -o $@ tools/msxtool/msxtool.c

$(SDK)/bin/msxtool: $(MSXTOOL)
	$(MSXTOOL) mkdir $(SDK)/bin
	$(MSXTOOL) cp $(MSXTOOL) $@

$(SDK)/bin/msxdsk: tools/msxdsk/msxdsk.c $(SDK)/bin/msxtool
	$(ALEFC) -o $@ tools/msxdsk/msxdsk.c

# the packers of msximg and msxzip, and the video encoder of msximg
PACK = tools/common/pack.c tools/common/pack.h
MGV  = tools/common/mgv.c tools/common/mgv.h

$(SDK)/bin/msximg: tools/msximg/msximg.c $(PACK) $(MGV) $(SDK)/bin/msxtool
	$(ALEFC) -o $@ tools/msximg/msximg.c tools/common/pack.c tools/common/mgv.c

$(SDK)/bin/msxloc: tools/msxloc/msxloc.c tools/msxloc/charmap.h $(SDK)/bin/msxtool
	$(ALEFC) -o $@ tools/msxloc/msxloc.c

$(SDK)/bin/msxzip: tools/msxzip/msxzip.c $(PACK) $(SDK)/bin/msxtool
	$(ALEFC) -o $@ tools/msxzip/msxzip.c tools/common/pack.c

install: sdk
	@[ -n "$(PREFIX)" ] || { echo "$(ALEFC) not found: give ALEFC=/path/alefc or PREFIX=dir"; exit 1; }
	$(MSXTOOL) rm $(DESTDIR)$(PREFIX)/lib/msxgl
	$(MSXTOOL) mkdir $(DESTDIR)$(PREFIX)/lib/msxgl $(DESTDIR)$(PREFIX)/bin
	$(MSXTOOL) cp -m 644 $(SDK)/include $(SDK)/config $(SDK)/lib $(SDK)/crt0 $(SDK)/target \
		$(SDK)/dos $(SDK)/templates $(SDK)/msxgl.mk $(DESTDIR)$(PREFIX)/lib/msxgl
	$(MSXTOOL) cp -m 755 $(TOOLS) $(DESTDIR)$(PREFIX)/bin

uninstall: $(MSXTOOL)
	@[ -n "$(PREFIX)" ] || { echo "$(ALEFC) not found: give ALEFC=/path/alefc or PREFIX=dir"; exit 1; }
	$(MSXTOOL) rm $(DESTDIR)$(PREFIX)/lib/msxgl $(DESTDIR)$(PREFIX)/bin/msxtool \
		$(DESTDIR)$(PREFIX)/bin/msxdsk $(DESTDIR)$(PREFIX)/bin/msximg $(DESTDIR)$(PREFIX)/bin/msxloc \
		$(DESTDIR)$(PREFIX)/bin/msxzip

clean: $(MSXTOOL)
	$(MSXTOOL) rm projects/template/build projects/template_msx2/build projects/targets/build \
		projects/samples/build projects/tests/video_frequency/build \
		projects/tests/regression/build projects/tests/features/build \
		projects/tests/compress/build projects/tests/mapper/build \
		projects/tests/sound/build projects/tests/device/build \
		projects/tests/library/build projects/tests/library/lib/build \
		projects/tests/movie/build projects/tests/jsx/build \
		projects/tests/dos/build build $(MSXTOOL)
