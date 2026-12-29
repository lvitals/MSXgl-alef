// msxzip: pack a file for the RLE unpackers of the engine
//
//   msxzip -rlep data.bin -o data.rlep [-def auto|N] [-nodef] [-nozero] [-mask]
//   msxzip -rle0 data.bin -o data.rl0
//   msxzip -rle4 data.bin -o data.rl4
//   msxzip -rle8 data.bin -o data.rl8
//
// -rlep   compress          chunks: default value, same byte, same 2 bytes, raw
//   -def N     the default value (0); auto: the one that gives the smallest data
//   -nodef     do not write it: it is 0 (COMPRESS_USE_RLEP_DEFAULT=FALSE)
//   -nozero    no terminator (COMPRESS_USE_RLEP_FIXSIZE=TRUE)
//   -mask      the type 2 of MSXzip 1.6 (COMPRESS_USE_RLEP_MASK=TRUE)
// -rle0   compress/rle0     runs of zeros and raw data
// -rle4   compress/rle4     runs of 4-bit values
// -rle8   compress/rle8     runs of bytes
//
// The packed data are the smallest of their format. They are unpacked and
// compared with the file before they are written.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned char u8;

#define INFINITE 0x7FFFFFFF

static u8 *data, *packed, *check;
static int size, packed_size;

// for each position: length of the run, and best chunk to start there
static int *run, *cost, *kind, *length;

static int def_value;
static int with_def = 1, with_zero = 1, with_mask;

static void fail(const char *msg, const char *arg)
{
	fprintf(stderr, "msxzip: %s%s%s\n", msg, arg ? ": " : "", arg ? arg : "");
	exit(1);
}

static void *alloc(size_t n)
{
	void *p = calloc(n ? n : 1, 1);
	if (!p)
		fail("out of memory", NULL);
	return p;
}

static void put(int b) { packed[packed_size++] = (u8)b; }

static void put_raw(int i, int n)
{
	memcpy(packed + packed_size, data + i, n);
	packed_size += n;
}

static void find_runs(void)
{
	for (int i = size - 1; i >= 0; i--)
		run[i] = (i + 1 < size && data[i + 1] == data[i]) ? run[i + 1] + 1 : 1;
}

static int min(int a, int b) { return a < b ? a : b; }

// a chunk of n bytes at i that takes c bytes: keep it if it is the best
static void try_chunk(int i, int k, int n, int c)
{
	if (c + cost[i + n] < cost[i]) {
		cost[i] = c + cost[i + n];
		kind[i] = k;
		length[i] = n;
	}
}

//-----------------------------------------------------------------------------
// RLE0, RLE4, RLE8

static void pack_rle0(void)
{
	for (int i = size - 1; i >= 0; i--) {
		cost[i] = INFINITE;
		if (data[i] == 0)
			for (int n = 1; n <= min(run[i], 127); n++)
				try_chunk(i, 1, n, 1);
		for (int n = 1; n <= min(size - i, 127); n++)
			try_chunk(i, 0, n, 1 + n);
	}
	for (int i = 0; i < size; i += length[i]) {
		put(kind[i] << 7 | length[i]);
		if (!kind[i])
			put_raw(i, length[i]);
	}
	put(0);
}

static int unpack_rle0(const u8 *p, u8 *out)
{
	int o = 0;
	while (*p) {
		int n = *p & 0x7F;
		if (*p++ & 0x80)
			memset(out + o, 0, n);
		else {
			memcpy(out + o, p, n);
			p += n;
		}
		o += n;
	}
	return o;
}

static int nibble(int i) { return i & 1 ? data[i / 2] & 15 : data[i / 2] >> 4; }

static void pack_rle4(void)
{
	for (int i = 0; i < size * 2;) {
		int n = 1;
		while (n < 15 && i + n < size * 2 && nibble(i + n) == nibble(i))
			n++;
		put(n << 4 | nibble(i));
		i += n;
	}
	put(0);
}

static int unpack_rle4(const u8 *p, u8 *out)
{
	int o = 0;
	for (; *p; p++)
		for (int n = *p >> 4; n; n--, o++) {
			if (o & 1)
				out[o / 2] |= *p & 15;
			else
				out[o / 2] = (u8)(*p << 4);
		}
	return o / 2;
}

static void pack_rle8(void)
{
	for (int i = 0; i < size;) {
		int n = min(run[i], 255);
		put(n);
		put(data[i]);
		i += n;
	}
	put(0);
}

static int unpack_rle8(const u8 *p, u8 *out)
{
	int o = 0;
	for (; *p; p += 2) {
		memset(out + o, p[1], *p);
		o += *p;
	}
	return o;
}

//-----------------------------------------------------------------------------
// RLEp

// the mask of the 6 bytes at i, or -1 if they do not have exactly 2 values
static int get_mask(int i, int *second)
{
	int mask = 0;
	if (i + 6 > size)
		return -1;
	*second = -1;
	for (int k = 0; k < 6; k++) {
		int v = data[i + k];
		if (v != data[i]) {
			if (*second >= 0 && v != *second)
				return -1;
			*second = v;
		}
		mask = mask << 1 | (v != data[i]);
	}
	return mask ? mask : -1;
}

// the best chunks for a default value; returns their size
static int parse_rlep(int def)
{
	int second;
	for (int i = size - 1; i >= 0; i--) {
		int max = min(run[i], 64);
		cost[i] = INFINITE;
		// a chunk of one default value would be the terminator
		if (data[i] == def)
			for (int n = with_zero ? 2 : 1; n <= max; n++)
				try_chunk(i, 0, n, 1);
		for (int n = 1; n <= max; n++)
			try_chunk(i, 1, n, 2);
		if (with_mask) {
			if (get_mask(i, &second) >= 0)
				try_chunk(i, 2, 6, 3);
		} else
			for (int n = 2; n <= 128 && i + n <= size
				&& data[i + n - 2] == data[i] && data[i + n - 1] == data[i + 1]; n += 2)
				try_chunk(i, 2, n, 3);
		for (int n = 1; n <= min(size - i, 64); n++)
			try_chunk(i, 3, n, 1 + n);
	}
	return cost[0];
}

static void pack_rlep(void)
{
	int second = 0;
	if (def_value < 0) {
		int best = INFINITE, used[256] = { 0 };
		for (int i = 0; i < size; i++)
			if (run[i] > 1)
				used[data[i]] = 1;
		def_value = 0;
		for (int v = 0; v < 256; v++)
			if (used[v]) {
				int c = parse_rlep(v);
				if (c < best) {
					best = c;
					def_value = v;
				}
			}
	}
	parse_rlep(def_value);
	if (with_def)
		put(def_value);
	for (int i = 0; i < size; i += length[i]) {
		switch (kind[i]) {
		case 0:
			put(length[i] - 1);
			break;
		case 1:
			put(0x40 | (length[i] - 1));
			put(data[i]);
			break;
		case 2:
			if (with_mask) {
				put(0x80 | get_mask(i, &second));
				put(data[i]);
				put(second);
			} else {
				put(0x80 | (length[i] / 2 - 1));
				put_raw(i, 2);
			}
			break;
		case 3:
			put(0xC0 | (length[i] - 1));
			put_raw(i, length[i]);
			break;
		}
	}
	if (with_zero)
		put(0);
}

static int unpack_rlep(const u8 *p, u8 *out)
{
	const u8 *end = packed + packed_size - (with_zero ? 1 : 0);
	int o = 0, def = with_def ? *p++ : 0;
	while (p < end) {
		int type = *p >> 6, n = (*p & 0x3F) + 1;
		if (with_zero && *p == 0)
			return -1;
		p++;
		if (type == 0)
			memset(out + o, def, n);
		else if (type == 1)
			memset(out + o, *p++, n);
		else if (type == 2 && with_mask) {
			int mask = n - 1;
			for (n = 0; n < 6; n++)
				out[o + n] = p[mask >> (5 - n) & 1];
			p += 2;
		} else if (type == 2) {
			n *= 2;
			for (int k = 0; k < n; k++)
				out[o + k] = p[k & 1];
			p += 2;
		} else {
			memcpy(out + o, p, n);
			p += n;
		}
		o += n;
	}
	return o;
}

//-----------------------------------------------------------------------------

int main(int argc, char **argv)
{
	static const struct {
		const char *name;
		void (*pack)(void);
		int (*unpack)(const u8 *, u8 *);
	} formats[] = {
		{ "-rlep", pack_rlep, unpack_rlep },
		{ "-rle0", pack_rle0, unpack_rle0 },
		{ "-rle4", pack_rle4, unpack_rle4 },
		{ "-rle8", pack_rle8, unpack_rle8 },
	};
	const char *in = NULL, *out = NULL;
	int format = -1, rlep_options = 0;

	for (int a = 1; a < argc; a++) {
		int f = 0;
		while (f < 4 && strcmp(argv[a], formats[f].name))
			f++;
		if (f < 4) {
			if (format >= 0)
				fail("only one format can be given", NULL);
			format = f;
		} else if (!strcmp(argv[a], "-o") && a + 1 < argc)
			out = argv[++a];
		else if (!strcmp(argv[a], "-def") && a + 1 < argc) {
			char *end;
			rlep_options = 1;
			a++;
			if (!strcmp(argv[a], "auto"))
				def_value = -1;
			else {
				long v = strtol(argv[a], &end, 0);
				if (end == argv[a] || *end || v < 0 || v > 255)
					fail("bad default value", argv[a]);
				def_value = (int)v;
			}
		} else if (!strcmp(argv[a], "-nodef"))
			with_def = 0, rlep_options = 1;
		else if (!strcmp(argv[a], "-nozero"))
			with_zero = 0, rlep_options = 1;
		else if (!strcmp(argv[a], "-mask"))
			with_mask = 1, rlep_options = 1;
		else if (argv[a][0] == '-')
			fail("unknown option", argv[a]);
		else if (in)
			fail("only one file can be given", argv[a]);
		else
			in = argv[a];
	}
	if (format < 0 || !in || !out) {
		fprintf(stderr, "usage: msxzip -rlep|-rle0|-rle4|-rle8 file -o file\n"
			"       with -rlep: [-def auto|N] [-nodef] [-nozero] [-mask]\n");
		return 1;
	}
	if (rlep_options && format != 0)
		fail("-def, -nodef, -nozero and -mask need -rlep", NULL);
	if (!with_def && def_value)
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
	data = alloc(size);
	if (fread(data, 1, size, f) != (size_t)size)
		fail("cannot read", in);
	fclose(f);

	packed = alloc((size_t)size * 2 + 16);	// the worst case: RLE4 and RLE8
	check = alloc((size_t)size + 256);
	run = alloc((size + 1) * sizeof(int));
	cost = alloc((size + 1) * sizeof(int));
	kind = alloc((size + 1) * sizeof(int));
	length = alloc((size + 1) * sizeof(int));
	find_runs();
	formats[format].pack();
	if (formats[format].unpack(packed, check) != size || memcmp(data, check, size))
		fail("internal error: the packed data are wrong", in);

	f = fopen(out, "wb");
	if (!f || fwrite(packed, 1, packed_size, f) != (size_t)packed_size || fclose(f))
		fail("cannot write", out);
	printf("%s: %d -> %d bytes (%d%%)\n", out, size, packed_size, (int)(100LL * packed_size / size));
	return 0;
}
