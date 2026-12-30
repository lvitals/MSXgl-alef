// msxzip: pack a file for the unpackers of the engine
//
//   msxzip -zx0 data.bin -o data.zx0 [-quick]
//   msxzip -pletter data.bin -o data.pl5 [-incsize]
//   msxzip -bitbuster|-bitbuster2|-lz48|-rle0|-rle4|-rle8|-rleb data.bin -o file
//   msxzip -rlep data.bin -o data.rlep [-def auto|N] [-nodef] [-nozero] [-mask]
//
// The formats and the modules that unpack them are in ../common/pack.h.
// -zx0
//   -quick     offsets up to 2176 only: faster, the data can be larger
// -pletter
//   -incsize  the size before the data (PLETTER_LENGTHINDATA=TRUE)
// -rlep
//   -def N     the default value (0); auto: the one that gives the smallest data
//   -nodef     do not write it: it is 0 (COMPRESS_USE_RLEP_DEFAULT=FALSE)
//   -nozero    no terminator (COMPRESS_USE_RLEP_FIXSIZE=TRUE)
//   -mask      the type 2 of MSXzip 1.6 (COMPRESS_USE_RLEP_MASK=TRUE)
//
// With every format, the data are unpacked and compared with the file before
// they are written.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../common/pack.h"

static void fail(const char *msg, const char *arg)
{
	fprintf(stderr, "msxzip: %s%s%s\n", msg, arg ? ": " : "", arg ? arg : "");
	exit(1);
}

int main(int argc, char **argv)
{
	const char *in = NULL, *out = NULL, *need = NULL;
	int format = -1, size, packed_size;
	PackOptions o = { 0 };
	u8 *data, *packed;

	for (int a = 1; a < argc; a++) {
		int f = argv[a][0] == '-' ? pack_find(argv[a] + 1) : -1;
		if (f >= 0) {
			if (format >= 0)
				fail("only one format can be given", NULL);
			format = f;
		} else if (!strcmp(argv[a], "-o") && a + 1 < argc)
			out = argv[++a];
		else if (!strcmp(argv[a], "-def") && a + 1 < argc) {
			char *end;
			need = "rlep";
			a++;
			if (!strcmp(argv[a], "auto"))
				o.def_value = -1;
			else {
				long v = strtol(argv[a], &end, 0);
				if (end == argv[a] || *end || v < 0 || v > 255)
					fail("bad default value", argv[a]);
				o.def_value = (int)v;
			}
		} else if (!strcmp(argv[a], "-nodef"))
			o.no_def = 1, need = "rlep";
		else if (!strcmp(argv[a], "-nozero"))
			o.no_zero = 1, need = "rlep";
		else if (!strcmp(argv[a], "-mask"))
			o.mask = 1, need = "rlep";
		else if (!strcmp(argv[a], "-incsize"))
			o.with_size = 1, need = "pletter";
		else if (!strcmp(argv[a], "-quick"))
			o.quick = 1, need = "zx0";
		else if (argv[a][0] == '-')
			fail("unknown option", argv[a]);
		else if (in)
			fail("only one file can be given", argv[a]);
		else
			in = argv[a];
		// each option belongs to one format
		if (need && format >= 0 && strcmp(need, pack_name(format)))
			fail("an option needs the format", need);
	}
	if (format < 0 || !in || !out) {
		fprintf(stderr, "usage: msxzip -format file -o file\n"
			"  -zx0 [-quick]  -pletter [-incsize]  -bitbuster  -bitbuster2  -lz48\n"
			"  -rle0  -rle4  -rle8  -rleb  -rlep [-def auto|N] [-nodef] [-nozero] [-mask]\n");
		return 1;
	}
	if (o.no_def && o.def_value)
		fail("-nodef needs the default value 0", NULL);

	FILE *f = fopen(in, "rb");
	if (!f)
		fail("cannot open", in);
	fseek(f, 0, SEEK_END);
	long len = ftell(f);
	rewind(f);
	if (len <= 0 || len > 0x1000000)
		fail("empty or too large", in);
	size = (int)len;
	data = malloc(size);
	if (!data || fread(data, 1, size, f) != (size_t)size)
		fail("cannot read", in);
	fclose(f);

	packed = pack(format, &o, data, size, &packed_size);
	if (!packed)
		fail("too large for the format", in);

	f = fopen(out, "wb");
	if (!f || fwrite(packed, 1, packed_size, f) != (size_t)packed_size || fclose(f))
		fail("cannot write", out);
	printf("%s: %d -> %d bytes (%d%%)\n", out, size, packed_size, (int)(100LL * packed_size / size));
	return 0;
}
