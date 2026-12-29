/* msximg: MSX image data for C, from a PNG
 *
 *   msximg in.png -out out.h [-name table] [-mode bmp|sprt] [-pos x y]
 *          [-size x y] [-num x y] [-gap x y] [-bpc 1|2|4|8|16]
 *          [-trans 0xRRGGBB] [-pal msx1|msx2|input n c...]
 *          [-l i8|i16|e8|e16 x y nx ny color...] [-copy [file]]
 *          [-nodate] [-notitle]
 *
 * The image is cut in numX x numY blocks of sizeX x sizeY pixels from
 * (posX, posY), gapX/gapY apart; each block is written as one entry of the
 * table:
 *   bmp   the pixels, bpc bits each: 1 (set: not the transparent color, or
 *         not black), 2 and 4 (the nearest color of the palette, 0 for the
 *         transparent one), 8 (GRB 3:3:2), 16 (GRB 5:5:5); the colors are
 *         first reduced to 3 bits per component (the 9-bit palette)
 *   sprt  8x8 sprite patterns, for each layer (-l): the points of the layer's
 *         colors (i) or of the others (e), 16x16 layers as their 4 quarters
 *         (top left, bottom left, top right, bottom right)
 * A generated palette (-pal custom) and compression are not supported.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define VERSION "1.22.1"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

static void
fail(const char *fmt, ...)
{
	va_list ap;

	fprintf(stderr, "msximg: ");
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	fprintf(stderr, "\n");
	exit(1);
}

static void *
xmalloc(size_t n)
{
	void *p = malloc(n ? n : 1);

	if(p == NULL)
		fail("out of memory");
	return p;
}

/*
 * Inflate (RFC 1951)
 */
struct Inflate
{
	const u8 *in;
	size_t inlen, pos;
	u32 bits;
	int nbits;
	u8 *out;
	size_t outlen, outcap;
};

struct Huffman
{
	short count[16];
	short symbol[320];
};

static int
getbits(struct Inflate *s, int n)
{
	u32 v;

	while(s->nbits < n){
		if(s->pos >= s->inlen)
			fail("PNG: truncated data");
		s->bits |= (u32)s->in[s->pos++] << s->nbits;
		s->nbits += 8;
	}
	v = s->bits & ((1UL << n) - 1);
	s->bits >>= n;
	s->nbits -= n;
	return (int)v;
}

static void
emit(struct Inflate *s, u8 b)
{
	if(s->outlen == s->outcap){
		u8 *p;

		s->outcap = s->outcap ? s->outcap * 2 : 65536;
		p = xmalloc(s->outcap);
		if(s->outlen)
			memcpy(p, s->out, s->outlen);
		free(s->out);
		s->out = p;
	}
	s->out[s->outlen++] = b;
}

static void
buildhuff(struct Huffman *h, const u8 *len, int n)
{
	short offs[16];
	int i;

	memset(h->count, 0, sizeof h->count);
	for(i = 0; i < n; i++)
		h->count[len[i]]++;
	h->count[0] = 0;
	offs[1] = 0;
	for(i = 1; i < 15; i++)
		offs[i + 1] = (short)(offs[i] + h->count[i]);
	for(i = 0; i < n; i++)
		if(len[i])
			h->symbol[offs[len[i]]++] = (short)i;
}

static int
decode(struct Inflate *s, const struct Huffman *h)
{
	int code = 0, first = 0, index = 0, len;

	for(len = 1; len < 16; len++){
		code |= getbits(s, 1);
		if(code - first < h->count[len])
			return h->symbol[index + (code - first)];
		index += h->count[len];
		first = (first + h->count[len]) << 1;
		code <<= 1;
	}
	fail("PNG: bad Huffman code");
	return 0;
}

static void
codes(struct Inflate *s, const struct Huffman *lit, const struct Huffman *dist)
{
	static const short lbase[] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31,
		35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
	static const short lext[] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2,
		3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
	static const short dbase[] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193,
		257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
	static const short dext[] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6,
		7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
	int sym;

	while((sym = decode(s, lit)) != 256){
		if(sym < 256)
			emit(s, (u8)sym);
		else{
			int len, d;
			size_t from;

			sym -= 257;
			if(sym >= 29)
				fail("PNG: bad length");
			len = lbase[sym] + getbits(s, lext[sym]);
			sym = decode(s, dist);
			if(sym >= 30)
				fail("PNG: bad distance");
			d = dbase[sym] + getbits(s, dext[sym]);
			if((size_t)d > s->outlen)
				fail("PNG: distance too far");
			from = s->outlen - (size_t)d;
			while(len--)
				emit(s, s->out[from++]);
		}
	}
}

static void
inflate(struct Inflate *s)
{
	int last;

	do{
		int type;

		last = getbits(s, 1);
		type = getbits(s, 2);
		if(type == 0){
			unsigned len;

			s->bits = 0;
			s->nbits = 0;
			if(s->pos + 4 > s->inlen)
				fail("PNG: truncated data");
			len = s->in[s->pos] | (unsigned)s->in[s->pos + 1] << 8;
			s->pos += 4;
			if(s->pos + len > s->inlen)
				fail("PNG: truncated data");
			while(len--)
				emit(s, s->in[s->pos++]);
		}else if(type == 1){
			static struct Huffman lit, dist;
			u8 len[288];
			int i;

			for(i = 0; i < 144; i++)
				len[i] = 8;
			for(; i < 256; i++)
				len[i] = 9;
			for(; i < 280; i++)
				len[i] = 7;
			for(; i < 288; i++)
				len[i] = 8;
			buildhuff(&lit, len, 288);
			for(i = 0; i < 30; i++)
				len[i] = 5;
			buildhuff(&dist, len, 30);
			codes(s, &lit, &dist);
		}else if(type == 2){
			static const u8 order[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
			struct Huffman lit, dist, cl;
			u8 len[320];
			int nlen, ndist, ncode, i, n;

			nlen = getbits(s, 5) + 257;
			ndist = getbits(s, 5) + 1;
			ncode = getbits(s, 4) + 4;
			memset(len, 0, sizeof len);
			for(i = 0; i < ncode; i++)
				len[order[i]] = (u8)getbits(s, 3);
			buildhuff(&cl, len, 19);
			for(n = 0; n < nlen + ndist; ){
				int sym = decode(s, &cl), rep = 0;
				u8 v = 0;

				if(sym < 16){
					len[n++] = (u8)sym;
					continue;
				}
				if(sym == 16){
					if(n == 0)
						fail("PNG: bad code lengths");
					v = len[n - 1];
					rep = 3 + getbits(s, 2);
				}else if(sym == 17)
					rep = 3 + getbits(s, 3);
				else
					rep = 11 + getbits(s, 7);
				if(n + rep > nlen + ndist)
					fail("PNG: bad code lengths");
				while(rep--)
					len[n++] = v;
			}
			buildhuff(&lit, len, nlen);
			buildhuff(&dist, len + nlen, ndist);
			codes(s, &lit, &dist);
		}else
			fail("PNG: bad block type");
	}while(!last);
}

/*
 * PNG: the pixels as 0xAARRGGBB, top row first
 */
static u32
be32(const u8 *p)
{
	return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3];
}

static int
paeth(int a, int b, int c)
{
	int p = a + b - c, pa = abs(p - a), pb = abs(p - b), pc = abs(p - c);

	if(pa <= pb && pa <= pc)
		return a;
	return pb <= pc ? b : c;
}

static u32 *
loadpng(const char *path, int *w, int *h)
{
	FILE *f = fopen(path, "rb");
	u8 *file, *idat = NULL, pal[256 * 4];
	size_t len, pos = 8, idatlen = 0;
	int width = 0, height = 0, depth = 0, type = 0, interlace = 0, channels, bpp, x, y, npal = 0;
	struct Inflate s;
	size_t stride;
	u8 *prev, *row;
	u32 *pix;
	long n;

	if(f == NULL)
		fail("cannot open %s", path);
	fseek(f, 0, SEEK_END);
	n = ftell(f);
	fseek(f, 0, SEEK_SET);
	if(n < 8)
		fail("%s: not a PNG", path);
	len = (size_t)n;
	file = xmalloc(len);
	if(fread(file, 1, len, f) != len)
		fail("cannot read %s", path);
	fclose(f);
	if(memcmp(file, "\x89PNG\r\n\x1a\n", 8) != 0)
		fail("%s: not a PNG", path);
	memset(pal, 0xFF, sizeof pal);
	while(pos + 12 <= len){
		u32 clen = be32(file + pos);
		const u8 *d = file + pos + 8;

		if(pos + 12 + clen > len)
			fail("%s: truncated", path);
		if(memcmp(file + pos + 4, "IHDR", 4) == 0){
			width = (int)be32(d);
			height = (int)be32(d + 4);
			depth = d[8];
			type = d[9];
			interlace = d[12];
		}else if(memcmp(file + pos + 4, "PLTE", 4) == 0){
			for(npal = 0; npal < (int)clen / 3 && npal < 256; npal++){
				pal[npal * 4] = d[npal * 3];
				pal[npal * 4 + 1] = d[npal * 3 + 1];
				pal[npal * 4 + 2] = d[npal * 3 + 2];
			}
		}else if(memcmp(file + pos + 4, "tRNS", 4) == 0 && type == 3){
			for(x = 0; x < (int)clen && x < 256; x++)
				pal[x * 4 + 3] = d[x];
		}else if(memcmp(file + pos + 4, "IDAT", 4) == 0){
			u8 *p = xmalloc(idatlen + clen);

			if(idatlen)
				memcpy(p, idat, idatlen);
			memcpy(p + idatlen, d, clen);
			free(idat);
			idat = p;
			idatlen += clen;
		}else if(memcmp(file + pos + 4, "IEND", 4) == 0)
			break;
		pos += 12 + clen;
	}
	if(width <= 0 || height <= 0 || idat == NULL)
		fail("%s: no image", path);
	if(interlace)
		fail("%s: interlaced PNG not supported", path);
	switch(type){
	case 0: channels = 1; break;
	case 2: channels = 3; break;
	case 3: channels = 1; break;
	case 4: channels = 2; break;
	case 6: channels = 4; break;
	default: fail("%s: bad color type", path); return NULL;
	}
	if(depth != 8 && !(depth < 8 && (type == 0 || type == 3)) && !(depth == 16 && type != 3))
		fail("%s: bad bit depth", path);

	memset(&s, 0, sizeof s);
	s.in = idat;
	s.inlen = idatlen;
	s.pos = 2;			/* the zlib header */
	inflate(&s);

	stride = ((size_t)width * channels * depth + 7) / 8;
	bpp = (channels * depth + 7) / 8;
	if(s.outlen < (stride + 1) * (size_t)height)
		fail("%s: truncated image data", path);
	pix = xmalloc(sizeof *pix * (size_t)width * height);
	prev = xmalloc(stride);
	memset(prev, 0, stride);
	for(y = 0; y < height; y++){
		u8 *line = s.out + y * (stride + 1);
		int filter = line[0];
		size_t i;

		row = line + 1;
		for(i = 0; i < stride; i++){
			int a = i >= (size_t)bpp ? row[i - bpp] : 0, b = prev[i], c = i >= (size_t)bpp ? prev[i - bpp] : 0;

			switch(filter){
			case 0: break;
			case 1: row[i] = (u8)(row[i] + a); break;
			case 2: row[i] = (u8)(row[i] + b); break;
			case 3: row[i] = (u8)(row[i] + ((a + b) >> 1)); break;
			case 4: row[i] = (u8)(row[i] + paeth(a, b, c)); break;
			default: fail("%s: bad filter", path);
			}
		}
		for(x = 0; x < width; x++){
			int r, g, b, a = 255, k = depth == 16 ? 2 : 1;
			const u8 *p = row + (size_t)x * channels * k;

			if(depth < 8){
				int v = (row[x * depth / 8] >> (8 - depth - (x * depth) % 8)) & ((1 << depth) - 1);

				if(type == 3){
					r = pal[v * 4];
					g = pal[v * 4 + 1];
					b = pal[v * 4 + 2];
					a = pal[v * 4 + 3];
				}else
					r = g = b = v * 255 / ((1 << depth) - 1);
			}else if(type == 3){
				r = pal[p[0] * 4];
				g = pal[p[0] * 4 + 1];
				b = pal[p[0] * 4 + 2];
				a = pal[p[0] * 4 + 3];
			}else if(type == 0 || type == 4){
				r = g = b = p[0];
				if(type == 4)
					a = p[k];
			}else{
				r = p[0];
				g = p[k];
				b = p[2 * k];
				if(type == 6)
					a = p[3 * k];
			}
			pix[(size_t)y * width + x] = (u32)a << 24 | (u32)r << 16 | (u32)g << 8 | (u32)b;
		}
		memcpy(prev, row, stride);
	}
	free(prev);
	free(s.out);
	free(idat);
	free(file);
	*w = width;
	*h = height;
	return pix;
}

/*
 * Parameters
 */
enum { ModeBitmap, ModeSprite };
enum { PalMSX1, PalMSX2, PalInput };

struct Layer
{
	int posX, posY, numX, numY, size16, include, ncolors;
	u32 colors[64];
};

static struct
{
	const char *inFile, *outFile, *tabName, *copyFile;
	int mode, posX, posY, sizeX, sizeY, gapX, gapY, numX, numY, bpc;
	int bUseTrans, palType, palOutCount, palOffset, palInCount;
	u32 transColor, palInput[16];
	int bTitle, bDate, bAddCopy, nlayers;
	struct Layer layers[16];
} P;

static const u32 PaletteMSX[17] = {
	0x000000, 0x000000, 0x3EB849, 0x74D07D, 0x5955E0, 0x8076F1, 0xB95E51, 0x65DBEF,
	0xDB6559, 0xFF897D, 0xCCC35E, 0xDED087, 0x3AA241, 0xB766B5, 0xCCCCCC, 0xFFFFFF,
	0x000000
};
static u32 CustomPalette[17];

/*
 * The C text
 */
static char *outData;
static size_t outLen, outCap;
static u32 TotalBytes;

static void
add(const char *fmt, ...)
{
	va_list ap;
	int n;

	for(;;){
		va_start(ap, fmt);
		n = vsnprintf(outData + outLen, outCap - outLen, fmt, ap);
		va_end(ap);
		if(n < 0)
			fail("format error");
		if(outLen + (size_t)n < outCap)
			break;
		{
			char *p;

			outCap = (outCap + (size_t)n) * 2 + 1024;
			p = xmalloc(outCap);
			if(outLen)
				memcpy(p, outData, outLen);
			free(outData);
			outData = p;
		}
	}
	outLen += (size_t)n;
}

static void comment(const char *s) { add("// %s\n", s); }
static void linebegin(void) { add("\t"); }

static void
lineend(const char *c)
{
	if(c && *c)
		add("// %s", c);
	add("\n");
}

static void
byte1(u8 d)
{
	add("0x%02X, ", d);
	TotalBytes += 1;
}

static void
bits8(u8 d)
{
	int i;

	add("0x%02X, /* ", d);
	for(i = 7; i >= 0; i--)
		add("%c", d >> i & 1 ? '#' : '.');
	add(" */ ");
	TotalBytes += 1;
}

static void
tablebegin(const char *name, const char *c)
{
	add("\n// %s\nconst unsigned char %s[] =\n{\n", c, name);
}

static void
tableend(const char *c)
{
	add("};\n");
	if(c && *c)
		add("// %s\n", c);
}

static void
spriteheader(int number)
{
	char b[64];

	sprintf(b, "Sprite[%i] (offset:%lu)", number, TotalBytes);
	comment(b);
}

static const char Rule[] = "\xe2\x94\x80";	/* the box drawing line */

static void
header(void)
{
	char b[1024];
	int i;

	if(P.bTitle){
		comment("\xe2\x96\x88\xe2\x96\x88\xe2\x96\x80\xe2\x96\x80\xe2\x96\x88\xe2\x96\x80\xe2\x96\x80\xe2\x96\x88\xe2\x96\x88\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x88\xe2\x96\x80\xe2\x96\x80\xe2\x96\x88 \xe2\x96\x84");
		comment("\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x80  \xe2\x96\x88\xe2\x96\x84  \xe2\x96\x80\xe2\x96\x88\xe2\x96\x88\xe2\x96\x84 \xe2\x96\x80 \xe2\x96\x84\xe2\x96\x88 \xe2\x96\x84  \xe2\x96\x84\xe2\x96\x88\xe2\x96\x84\xe2\x96\x88 \xe2\x96\x84\xe2\x96\x80\xe2\x96\x88\xe2\x96\x88");
		comment("\xe2\x96\x88  \xe2\x96\x88 \xe2\x96\x88  \xe2\x96\x80\xe2\x96\x80  \xe2\x96\x84\xe2\x96\x88  \xe2\x96\x88  \xe2\x96\x88 \xe2\x96\x88\xe2\x96\x88 \xe2\x96\x88\xe2\x96\x88 \xe2\x96\x88  \xe2\x96\x80\xe2\x96\x88\xe2\x96\x88");
		comment("\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80\xe2\x96\x80          \xe2\x96\x80\xe2\x96\x80");
	}
	if(P.bDate){
		time_t t = time(NULL);
		char *lt = asctime(localtime(&t));

		lt[strlen(lt) - 1] = 0;
		sprintf(b, "Data generated using MSXimg %s on %s", VERSION, lt);
	}else
		sprintf(b, "Data generated using MSXimg %s", VERSION);
	comment(b);
	comment("by Guillaume \"Aoineko\" Blanchard (2022) under CC BY-SA free license");
	b[0] = 0;
	for(i = 0; i < 77; i++)
		strcat(b, Rule);
	comment(b);
	if(P.bAddCopy){
		FILE *f = fopen(P.copyFile, "rb");
		char line[1024];

		while(f && fgets(line, sizeof line, f)){
			line[strcspn(line, "\n")] = 0;
			comment(line);
		}
		if(f)
			fclose(f);
		comment(b);
	}
	comment("Generation parameters:");
	sprintf(b, " - Input file:     %s", P.inFile);
	comment(b);
	sprintf(b, " - Mode:           %s", P.mode == ModeSprite ? "Sprite" : "Bitmap");
	comment(b);
	sprintf(b, " - Start position: %i, %i", P.posX, P.posY);
	comment(b);
	sprintf(b, " - Sprite size:    %i, %i (gap: %i, %i)", P.sizeX, P.sizeY, P.gapX, P.gapY);
	comment(b);
	sprintf(b, " - Sprite count:   %i, %i", P.numX, P.numY);
	comment(b);
	sprintf(b, " - Color count:    %i (Transparent: #%06lX)", 1 << P.bpc, P.transColor);
	comment(b);
	sprintf(b, " - Palette mode:   %s [%i:%i]", P.palType == PalMSX1 ? "MSX1" : P.palType == PalMSX2 ? "MSX2" : "Input",
		P.palOffset, P.palOffset + P.palOutCount - 1);
	comment(b);
	if(P.palInCount){
		sprintf(b, " - Palette input:  %i (", P.palInCount);
		for(i = 0; i < P.palInCount; i++)
			sprintf(b + strlen(b), "%s#%06lX", i ? " " : "", P.palInput[i]);
		strcat(b, ")");
		comment(b);
	}
	comment(" - Compressor:     None");
	comment(" - Skip empty:     FALSE");
}

static void
writeout(void)
{
	FILE *f = fopen(P.outFile, "wb");

	if(f == NULL || fwrite(outData, 1, outLen, f) != outLen || fclose(f) != 0)
		fail("cannot write %s", P.outFile);
}

/*
 * Colors
 */
static u32
color9(u32 c)
{
	return (c & 0x00E0E0E0UL) | 0x00101010UL;
}

static u8
nearest(u32 color, const u32 *pal, int count, int offset)
{
	int i, best = 0, bestw = 256 * 4;
	int r = (int)(color >> 16 & 0xFF), g = (int)(color >> 8 & 0xFF), b = (int)(color & 0xFF);

	/* the last index tried is one past the palette, as the original does */
	for(i = offset; i <= count + offset; i++){
		int pr = (int)(pal[i] >> 16 & 0xFF), pg = (int)(pal[i] >> 8 & 0xFF), pb = (int)(pal[i] & 0xFF);
		int w = abs(pr - r) + abs(pg - g) + abs(pb - b);

		if(w < bestw){
			bestw = w;
			best = i;
		}
	}
	return (u8)best;
}

static u8
grb8(u32 color, int trans, u32 transRGB)
{
	int R = (int)(color >> 16 & 0xFF), G = (int)(color >> 8 & 0xFF), B = (int)(color & 0xFF);
	int r = ((18 + R) * 7 / 255) & 7, g = ((18 + G) * 7 / 255) & 7, b = ((42 + B) * 3 / 255) & 3;
	u8 c8 = (u8)((g << 5) + (r << 2) + b);

	if(trans){
		if(color == transRGB)
			c8 = 0;
		else if(c8 == 0)
			c8 = G > R ? 0x20 : 0x04;
	}
	return c8;
}

static u16
grb16(u32 color, int trans, u32 transRGB)
{
	int R = (int)(color >> 16 & 0xFF), G = (int)(color >> 8 & 0xFF), B = (int)(color & 0xFF);
	u16 c16 = (u16)(((((4 + G) * 31 / 255) & 0x1F) << 10) + ((((4 + R) * 31 / 255) & 0x1F) << 5) + (((4 + B) * 31 / 255) & 0x1F));

	if(trans){
		if(color == transRGB)
			c16 = 0;
		else if(c16 == 0)
			c16 = (u16)((((5 * 31 / 255) & 0x1F) << 10) + (((5 * 31 / 255) & 0x1F) << 5) + ((5 * 31 / 255) & 0x1F));
	}
	return c16;
}

static const u32 *
palette(void)
{
	return P.palType == PalInput ? CustomPalette : PaletteMSX;
}

/*
 * Bitmap
 */
static void
exportbitmap(u32 *raw, int imageX, int imageY)
{
	u32 transRGB = 0xFFFFFF & color9(P.transColor);
	int nx, ny, i, j;
	size_t k;
	char b[64];

	for(k = 0; k < (size_t)imageX * imageY; k++)
		raw[k] = color9(raw[k]);
	if(P.palType == PalInput)
		for(i = 0; i < P.palInCount; i++)
			CustomPalette[i] = color9(P.palInput[i]);
	if(P.sizeX == 0 || P.sizeY == 0){
		P.posX = P.posY = 0;
		P.sizeX = imageX;
		P.sizeY = imageY;
		P.numX = P.numY = 1;
	}

	header();
	tablebegin(P.tabName, "Data table");
	for(ny = 0; ny < P.numY; ny++)
		for(nx = 0; nx < P.numX; nx++){
			spriteheader(nx + ny * P.numX);
			for(j = 0; j < P.sizeY; j++){
				u8 byte = 0;

				linebegin();
				for(i = 0; i < P.sizeX; i++){
					long pixel = P.posX + i + (long)nx * (P.sizeX + P.gapX) +
						(long)(P.posY + j + ny * (P.sizeY + P.gapY)) * imageX;
					u32 rgb;
					u8 c;

					if(pixel < 0 || pixel >= (long)imageX * imageY)
						fail("block outside the image");
					rgb = 0xFFFFFF & raw[pixel];
					switch(P.bpc){
					case 16:{
						u16 c16 = grb16(rgb, P.bUseTrans, transRGB);

						byte1((u8)(c16 & 0xFF));
						byte1((u8)(c16 >> 8));
						break;
					}
					case 8:
						byte1(grb8(rgb, P.bUseTrans, transRGB));
						break;
					case 4:
						c = P.bUseTrans && rgb == transRGB ? 0 : nearest(rgb, palette(), P.palOutCount, P.palOffset);
						c &= 0x0F;
						byte |= (i & 1) == 0 ? (u8)(c << 4) : c;
						if((i & 1) == 1 || i == P.sizeX - 1){
							byte1(byte);
							byte = 0;
						}
						break;
					case 2:
						c = P.bUseTrans && rgb == transRGB ? 0 : nearest(rgb, palette(), P.palOutCount, P.palOffset);
						c &= 0x03;
						byte |= (u8)(c << (6 - 2 * (i & 3)));
						if((i & 3) == 3 || i == P.sizeX - 1){
							byte1(byte);
							byte = 0;
						}
						break;
					case 1:
						/* the bit of a point is its place in the whole image */
						if(P.bUseTrans ? rgb != transRGB : rgb != 0)
							byte |= (u8)(1 << (7 - (pixel & 7)));
						if((pixel & 7) == 7 || i == P.sizeX - 1){
							bits8(byte);
							byte = 0;
						}
						break;
					default:
						fail("-bpc %i not supported", P.bpc);
					}
				}
				lineend("");
			}
		}
	sprintf(b, "Total size : %lu bytes", TotalBytes);
	tableend(b);
}

/*
 * Sprites
 */
static int
inlayer(const struct Layer *l, u32 c24)
{
	int i, found = 0;

	for(i = 0; i < l->ncolors; i++)
		if(l->colors[i] == c24)
			found = 1;
	return l->include ? found : !found;
}

static void
spritedata(const struct Layer *l, int sid, int x, int y, const u32 *raw, int imageX, int imageY)
{
	int i, j;

	spriteheader(sid);
	for(j = 0; j < 8; j++){
		u8 byte = 0;

		for(i = 0; i < 8; i++){
			long idx = (x + i) + (long)(y + j) * imageX;

			if(idx < 0 || idx >= (long)imageX * imageY)
				fail("sprite outside the image");
			if(inlayer(l, 0xFFFFFF & raw[idx]))
				byte |= (u8)(1 << (7 - i));
		}
		linebegin();
		bits8(byte);
		lineend("");
	}
}

static void
exportsprite(const u32 *raw, int imageX, int imageY)
{
	int nx, ny, l, sid = 0;
	unsigned i, j;
	char b[128];

	if(P.nlayers == 0){
		struct Layer *d = &P.layers[P.nlayers++];
		int size;

		d->size16 = P.sizeX == 16 && P.sizeY == 16;
		d->include = 0;
		d->posX = d->posY = 0;
		size = d->size16 ? 16 : 8;
		d->numX = (P.sizeX + size - 1) / size;
		d->numY = (P.sizeY + size - 1) / size;
		d->ncolors = 1;
		d->colors[0] = P.transColor;
	}
	header();
	tablebegin(P.tabName, "Sprites table");
	for(ny = 0; ny < P.numY; ny++)
		for(nx = 0; nx < P.numX; nx++){
			sprintf(b, "======== Frame[%i]", nx + ny * P.numX);
			comment(b);
			for(l = 0; l < P.nlayers; l++){
				const struct Layer *L = &P.layers[l];

				sprintf(b, "---- Layer[%i] (%s %i,%i %i,%i %s %i)", l, L->size16 ? "16x16" : "8x8",
					L->posX, L->posY, L->numX, L->numY, L->include ? "inc" : "dec", L->ncolors);
				comment(b);
				for(j = 0; j < (unsigned)L->numY; j++)
					for(i = 0; i < (unsigned)L->numX; i++){
						int size = L->size16 ? 16 : 8;
						int x = P.posX + nx * (P.sizeX + P.gapX) + L->posX + (int)i * size;
						int y = P.posY + ny * (P.sizeY + P.gapY) + L->posY + (int)j * size;

						spritedata(L, sid++, x, y, raw, imageX, imageY);
						if(L->size16){
							spritedata(L, sid++, x, y + 8, raw, imageX, imageY);
							spritedata(L, sid++, x + 8, y, raw, imageX, imageY);
							spritedata(L, sid++, x + 8, y + 8, raw, imageX, imageY);
						}
					}
			}
		}
	sprintf(b, "Patterns size: %lu Bytes", TotalBytes);
	tableend(b);
}

/*
 * Options
 */
static u32
value(const char *s)
{
	static const struct { const char *name; u32 v; } named[] = {
		{ "1K", 1024UL }, { "2K", 2048UL }, { "4K", 4096UL }, { "8K", 8192UL },
		{ "16K", 16384UL }, { "24K", 24576UL }, { "32K", 32768UL }, { "48K", 49152UL },
		{ "64K", 65536UL }, { "128K", 131072UL }, { "256K", 262144UL }, { "512K", 524288UL },
		{ "1M", 1048576UL }, { "2M", 2097152UL }, { "4M", 4194304UL }, { "8M", 8388608UL },
	};
	size_t i;

	for(i = 0; i < sizeof named / sizeof named[0]; i++)
		if(strcmp(s, named[i].name) == 0)
			return named[i].v;
	if(s[0] == '0' && s[1] == 'x')
		return strtoul(s, NULL, 16);
	return (u32)atol(s);
}

static u32
cvalue(const char *s)
{
	return strtoul(s, NULL, 0);
}

int
main(int argc, char **argv)
{
	int i, w, h;
	u32 *raw;

	if(argc < 2 || argv[1][0] == '-')
		fail("usage: msximg in.png -out out.h [options]");
	P.inFile = argv[1];
	P.tabName = "table";
	P.mode = ModeBitmap;
	P.numX = P.numY = 1;
	P.bpc = 8;
	P.palType = PalMSX1;
	P.palOutCount = -1;
	P.palOffset = 1;
	P.bTitle = P.bDate = 1;
	for(i = 2; i < argc; i++){
		const char *a = argv[i];

#define NEED(n) if(i + (n) >= argc) fail("%s: missing value", a)
		if(strcmp(a, "-out") == 0){
			NEED(1);
			P.outFile = argv[++i];
		}else if(strcmp(a, "-name") == 0){
			NEED(1);
			P.tabName = argv[++i];
		}else if(strcmp(a, "-mode") == 0){
			NEED(1);
			i++;
			if(strcmp(argv[i], "bmp") == 0)
				P.mode = ModeBitmap;
			else if(strcmp(argv[i], "sprt") == 0)
				P.mode = ModeSprite;
			else
				fail("-mode %s not supported", argv[i]);
		}else if(strcmp(a, "-pos") == 0 || strcmp(a, "-size") == 0 || strcmp(a, "-num") == 0 || strcmp(a, "-gap") == 0){
			int *v = a[1] == 'p' ? &P.posX : a[1] == 's' ? &P.sizeX : a[1] == 'n' ? &P.numX : &P.gapX;

			NEED(2);
			v[0] = (int)value(argv[++i]);
			v[1] = (int)value(argv[++i]);
		}else if(strcmp(a, "-bpc") == 0){
			NEED(1);
			P.bpc = (int)value(argv[++i]);
		}else if(strcmp(a, "-trans") == 0){
			NEED(1);
			P.transColor = cvalue(argv[++i]);
			P.bUseTrans = 1;
		}else if(strcmp(a, "-pal") == 0){
			NEED(1);
			i++;
			if(strcmp(argv[i], "msx1") == 0)
				P.palType = PalMSX1;
			else if(strcmp(argv[i], "msx2") == 0)
				P.palType = PalMSX2;
			else if(strcmp(argv[i], "input") == 0){
				int j;

				NEED(1);
				P.palType = PalInput;
				P.palInCount = (int)value(argv[++i]);
				if(P.palInCount > 16)
					fail("-pal input: at most 16 colors");
				NEED(P.palInCount);
				for(j = 0; j < P.palInCount; j++)
					P.palInput[j] = value(argv[++i]);
				P.palOutCount = P.palInCount;
			}else
				fail("-pal %s not supported", argv[i]);
		}else if(strcmp(a, "-l") == 0){
			struct Layer *l;

			if(P.nlayers == (int)(sizeof P.layers / sizeof P.layers[0]))
				fail("too many layers");
			l = &P.layers[P.nlayers++];
			NEED(5);
			i++;
			l->size16 = strcmp(argv[i], "i16") == 0 || strcmp(argv[i], "e16") == 0;
			l->include = argv[i][0] == 'i';
			l->posX = (int)value(argv[++i]);
			l->posY = (int)value(argv[++i]);
			l->numX = (int)value(argv[++i]);
			l->numY = (int)value(argv[++i]);
			while(i < argc - 1 && argv[i + 1][0] != '-'){
				if(l->ncolors == (int)(sizeof l->colors / sizeof l->colors[0]))
					fail("too many layer colors");
				l->colors[l->ncolors++] = cvalue(argv[++i]);
			}
			if(l->ncolors == 0)
				l->colors[l->ncolors++] = l->include ? 0xFFFFFF : 0x000000;
		}else if(strcmp(a, "-copy") == 0){
			P.bAddCopy = 1;
			if(i < argc - 1 && argv[i + 1][0] != '-')
				P.copyFile = argv[++i];
			else{
				static char name[1024];
				const char *dot = strrchr(P.inFile, '.');
				size_t n = dot ? (size_t)(dot - P.inFile) : strlen(P.inFile);

				if(n + 5 > sizeof name)
					fail("name too long");
				sprintf(name, "%.*s.txt", (int)n, P.inFile);
				P.copyFile = name;
			}
		}else if(strcmp(a, "-nodate") == 0)
			P.bDate = 0;
		else if(strcmp(a, "-notitle") == 0)
			P.bTitle = 0;
		else
			fail("%s not supported", a);
#undef NEED
	}
	if(P.outFile == NULL)
		fail("-out is needed");
	if(P.palOutCount < 0){
		if(P.bpc == 2)
			P.palOutCount = 4 - P.palOffset;
		else if(P.bpc == 4)
			P.palOutCount = 16 - P.palOffset;
	}
	if(P.bpc == 2 && P.palType != PalInput)
		fail("-bpc 2 needs -pal input");
	if((P.bpc == 2 || P.bpc == 4) && P.palOutCount > 16)
		fail("too many palette colors");

	raw = loadpng(P.inFile, &w, &h);
	if(P.mode == ModeSprite)
		exportsprite(raw, w, h);
	else
		exportbitmap(raw, w, h);
	writeout();
	free(raw);
	return 0;
}
