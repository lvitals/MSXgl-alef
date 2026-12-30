/* msximg: MSX image data for C, from a PNG
 *
 *   msximg in.png -out out.h|out.bin [-name table] [-mode mode] [-pos x y]
 *          [-size x y] [-num x y] [-gap x y] [-bpc 1|2|4|8|16] [-color mode]
 *          [-trans 0xRRGGBB] [-pal msx1|msx2|custom|input n c...]
 *          [-paloff n] [-palcount n] [-pal16] [-pal24]
 *          [-l i8|i16|e8|e16 x y nx ny color...]
 *          [-tiles3banks] [-tilesunique] [-offset n]
 *          [-compress format] [-split n] [-tabdef] [-copy [file]] [-nodate]
 *          [-notitle]
 *          mgv: [-frameskip 1..15] [-freq 50|60] [-double] [-loop]
 *          [-seg 8K|16K|0] [-head full|short|none] [-load percent]
 *
 * The modes:
 *   bmp   the pixels of numX x numY blocks of sizeX x sizeY pixels from
 *         (posX, posY), gapX/gapY apart, in the format of -color:
 *           p1            (-bpc 1) set: not the transparent color, or not black
 *           p2 p4 p6      (-bpc 2, 4) the nearest color of the palette, 0 for
 *                         the transparent one; p6 (one byte) for the V9990
 *           rgb8 rgb16    (-bpc 8, 16) GRB 3:3:2 and GRB 5:5:5
 *           yjk yjkp      SCREEN 12, and SCREEN 10 with a palette
 *           yuv yuvp      the same of the V9990
 *   sprt  8x8 sprite patterns of the same blocks, for each layer (-l): the
 *         points of the layer's colors (i) or of the others (e), 16x16 layers
 *         as their 4 quarters (top left, bottom left, top right, bottom right)
 *   gm2   SCREEN 2 and 4, the area of -pos and -size: the names, the patterns
 *         and the colors (two for each line of 8 pixels) of its tiles
 *   gm2i  the same in two frames to be shown in turn, whose colors mix
 *   mc    SCREEN 3: the names and the patterns, blocks of 4x4 pixels
 *   mgv   a video (engine/src/mgv/mgv.txt), -color p4 (default), p2, rgb8,
 *         yjk or yjkp. Its frames are the blocks of the image, or the images
 *         in.png, when it has a number (frames/%04d.png: from 0 or 1), of 256
 *         or 512 pixels in width. The palette, one for all the frames, is in
 *         the video
 *   sc2 ... sc12   the mode and the colors of a screen
 *
 * The palette of -pal custom is made from the image, and written in a table
 * for VDP_SetPalette (-pal16: the color 0 too, for VDP_USE_PALETTE16=TRUE) or
 * V9_SetPalette (-pal24). Each other table can be packed
 * (-compress: the formats of ../common/pack.h) and cut in tables of at most n
 * bytes (-split), for the segments of a ROM. A .bin file has the bytes only,
 * one file for each table. -tabdef writes out_def.h with the sizes of the
 * tables, and the unpacked part of the data that each one has.
 *
 * A frame of the video is shown each -frameskip frames of the screen (6) of
 * -freq Hz (60). -double makes the frames for the double buffer of the player.
 * The data is for segments of -seg bytes (16K; 0: only one). -load is the part
 * of the time that the player can use to decode, in % (85): with less, the
 * video is larger.
 */
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../common/pack.h"
#include "../common/mgv.h"

#define VERSION "1.22.1"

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
enum { ModeBitmap, ModeSprite, ModeGM2, ModeGM2i, ModeMC, ModeMGV };
enum { PalMSX1, PalMSX2, PalInput, PalCustom };
enum { ColorP1, ColorP2, ColorP4, ColorP6, ColorRGB8, ColorRGB16, ColorYJK, ColorYJKP, ColorYUV, ColorYUVP };

static const struct { const char *name; int bpc, pal; } Colors[] = {
	{ "p1", 1, 0 }, { "p2", 2, 4 }, { "p4", 4, 16 }, { "p6", 8, 64 }, { "rgb8", 8, 0 }, { "rgb16", 16, 0 },
	{ "yjk", 8, 0 }, { "yjkp", 8, 16 }, { "yuv", 8, 0 }, { "yuvp", 8, 16 },
};
static const char *const ModeNames[] = { "Bitmap", "Sprite", "GM2", "GM2i", "Multicolor", "MGV" };

/* the screens: the mode and the colors */
static const struct { const char *name; int mode, color; } Screens[] = {
	{ "bmp", ModeBitmap, -1 }, { "sprt", ModeSprite, -1 }, { "gm2", ModeGM2, -1 }, { "gm2i", ModeGM2i, -1 },
	{ "mc", ModeMC, -1 }, { "sc2", ModeGM2, -1 }, { "sc3", ModeMC, -1 }, { "sc4", ModeGM2, -1 },
	{ "sc5", ModeBitmap, ColorP4 }, { "sc6", ModeBitmap, ColorP2 }, { "sc7", ModeBitmap, ColorP4 },
	{ "sc8", ModeBitmap, ColorRGB8 }, { "sc10", ModeBitmap, ColorYJKP }, { "sc11", ModeBitmap, ColorYJKP },
	{ "sc12", ModeBitmap, ColorYJK }, { "mgv", ModeMGV, -1 },
};
#define COUNT(a) (int)(sizeof (a) / sizeof (a)[0])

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
	u32 transColor, palInput[64];
	int color, pal24, pal16, tabdef, banks, unique, offset, comp, split, bin;
	PackOptions pack;
	MgvOptions mgv;
	int bTitle, bDate, bAddCopy, nlayers;
	struct Layer layers[16];
} P;

static const u32 PaletteMSX[17] = {
	0x000000, 0x000000, 0x3EB849, 0x74D07D, 0x5955E0, 0x8076F1, 0xB95E51, 0x65DBEF,
	0xDB6559, 0xFF897D, 0xCCC35E, 0xDED087, 0x3AA241, 0xB766B5, 0xCCCCCC, 0xFFFFFF,
	0x000000
};
/* pal_msx2.h: 3 bits for each component */
static const u32 PaletteMSX2[17] = {
	0x000000, 0x000000, 0x24DB24, 0x6DFF6D, 0x2424FF, 0x496DFF, 0xB62424, 0x49DBFF,
	0xFF2424, 0xFF6D6D, 0xDBDB24, 0xDBDB92, 0x249224, 0xDB49B6, 0xB6B6B6, 0xFFFFFF,
	0x000000
};
static u32 CustomPalette[65];

/*
 * The C text
 */
static char *outData;
static size_t outLen, outCap;
static u32 TotalBytes;

/* the bytes of the tables, and where their units begin (a line, a tile...):
 * the places where a table can be cut */
struct Table
{
	char name[256];
	u8 *data;
	int len, from, unpacked;
};
static struct Table *Tables;
static int ntables;
static u8 *bytes;
static int nbytes, capbytes;
static int *units;
static int nunits, capunits;
static size_t tableText;
static char tableName[200];
static const char *tableComment;

static void *
grow(void *old, int n, int *cap, size_t size)
{
	void *p;

	if(n < *cap)
		return old;
	*cap = *cap ? *cap * 2 : 4096;
	p = xmalloc(*cap * size);
	if(n)
		memcpy(p, old, n * size);
	free(old);
	return p;
}

static void
addbyte(u8 d)
{
	bytes = grow(bytes, nbytes, &capbytes, 1);
	bytes[nbytes++] = d;
	TotalBytes++;
}

static void
unit(void)
{
	units = grow(units, nunits, &capunits, sizeof *units);
	units[nunits++] = nbytes;
}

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
	addbyte(d);
}

static void
bits8(u8 d)
{
	int i;

	add("0x%02X, /* ", d);
	for(i = 7; i >= 0; i--)
		add("%c", d >> i & 1 ? '#' : '.');
	add(" */ ");
	addbyte(d);
}

static void
tabletext(const char *name, const char *c)
{
	add("\n// %s\nconst unsigned char %s[] =\n{\n", c, name);
}

/* the table of the name of the option, with this at its end */
static void
tablebegin(const char *suffix, const char *c)
{
	if(strlen(P.tabName) + strlen(suffix) >= sizeof tableName)
		fail("name too long");
	sprintf(tableName, "%s%s", P.tabName, suffix);
	tableComment = c;
	tableText = outLen;
	nbytes = nunits = 0;
	tabletext(tableName, c);
}

static void
addtable(const char *name, const u8 *data, int len, int from, int unpacked)
{
	struct Table *t = xmalloc((ntables + 1) * sizeof *t);

	if(ntables)
		memcpy(t, Tables, ntables * sizeof *t);
	free(Tables);
	Tables = t;
	t += ntables++;
	strcpy(t->name, name);
	t->data = xmalloc(len);
	memcpy(t->data, data, len);
	t->len = len;
	t->from = from;
	t->unpacked = unpacked;
}

/* NULL: too large for the format, but it can be cut */
static u8 *
packpart(int start, int end, int *len)
{
	u8 *p;

	if(P.comp < 0){
		p = xmalloc(end - start);
		memcpy(p, bytes + start, end - start);
		*len = end - start;
	}else if((p = pack(P.comp, &P.pack, bytes + start, end - start, len)) == NULL && !P.split)
		fail("%s: too large for %s", tableName, pack_name(P.comp));
	return p;
}

/* the end of a table to pack and cut: its text is written again */
static void
tablepack(void)
{
	int first = 0, part = 0, i;

	outLen = tableText;
	TotalBytes -= nbytes;
	if(nunits == 0 || nbytes == 0)
		fail("%s: no data", tableName);
	i = nunits;
	unit();
	nunits = i;		/* units[nunits] is the end */
	while(first < nunits){
		/* the units that fit: lo do, hi do not. All of them first, then as
		 * many as the size of the last try tells, to about the last 2% */
		int lo = first, hi = nunits + 1, n = nunits, len = 0, start = units[first];
		u8 *best = NULL;
		char name[256], b[512];

		for(;;){
			int l = 0;
			u8 *p = packpart(start, units[n], &l);
			double fit = p != NULL ? (double)(units[n] - start) * P.split / l * (P.comp < 0 ? 1 : 0.99) : (units[n] - start) / 2;

			if(p != NULL && (!P.split || l <= P.split)){
				free(best);
				best = p;
				len = l;
				lo = n;
			}else{
				free(p);
				hi = n;
			}
			if(lo == nunits || hi - lo <= 1 || (P.comp >= 0 && len >= P.split - P.split / 50))
				break;
			for(n = lo + 1; n < hi - 1 && units[n + 1] - start <= fit; n++)
				;
		}
		if(best == NULL)
			fail("%s: %i bytes that cannot be cut take more than %i", tableName, units[first + 1] - start, P.split);
		if(P.split)
			sprintf(name, "%s_%i", tableName, part);
		else
			strcpy(name, tableName);
		tabletext(name, tableComment);
		if(P.split){
			sprintf(b, "Part %i: from the byte %i (0x%04X)", part, start, (unsigned)start);
			comment(b);
		}
		if(P.comp >= 0){
			sprintf(b, "%s: %i -> %i bytes (%sRAM, %sVRAM)", pack_name(P.comp), units[lo] - start, len,
				pack_unpacker(P.comp), pack_unpacker(P.comp));
			comment(b);
		}
		for(i = 0; i < len; i++){
			if(i % 16 == 0)
				linebegin();
			add("0x%02X, ", best[i]);
			if(i % 16 == 15 || i == len - 1)
				add("\n");
		}
		TotalBytes += len;
		add("};\n");
		addtable(name, best, len, start, units[lo] - start);
		printf("%s: %i -> %i bytes\n", name, units[lo] - start, len);
		free(best);
		first = lo;
		part++;
	}
}

static void
tableend(const char *c)
{
	if(P.comp >= 0 || P.split){
		tablepack();
		return;
	}
	addtable(tableName, bytes, nbytes, 0, nbytes);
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
	sprintf(b, " - Mode:           %s", ModeNames[P.mode]);
	comment(b);
	sprintf(b, " - Start position: %i, %i", P.posX, P.posY);
	comment(b);
	sprintf(b, " - Sprite size:    %i, %i (gap: %i, %i)", P.sizeX, P.sizeY, P.gapX, P.gapY);
	comment(b);
	sprintf(b, " - Sprite count:   %i, %i", P.numX, P.numY);
	comment(b);
	if(P.color >= ColorYJK || P.color == ColorP6)
		sprintf(b, " - Color mode:     %s (Transparent: #%06lX)", Colors[P.color].name, P.transColor);
	else
		sprintf(b, " - Color count:    %i (Transparent: #%06lX)", 1 << P.bpc, P.transColor);
	comment(b);
	sprintf(b, " - Palette mode:   %s [%i:%i]", P.palType == PalMSX1 ? "MSX1" : P.palType == PalMSX2 ? "MSX2" : P.palType == PalCustom ? "Custom" : "Input",
		P.palOffset, P.palOffset + P.palOutCount - 1);
	comment(b);
	if(P.palInCount){
		sprintf(b, " - Palette input:  %i (", P.palInCount);
		for(i = 0; i < P.palInCount; i++)
			sprintf(b + strlen(b), "%s#%06lX", i ? " " : "", P.palInput[i]);
		strcat(b, ")");
		comment(b);
	}
	sprintf(b, " - Compressor:     %s", P.comp < 0 ? "None" : pack_name(P.comp));
	comment(b);
	if(P.split){
		sprintf(b, " - Split:          %i bytes", P.split);
		comment(b);
	}
	comment(" - Skip empty:     FALSE");
}

static void
writefile(const char *path, const void *data, size_t len)
{
	FILE *f = fopen(path, "wb");

	if(f == NULL || fwrite(data, 1, len, f) != len || fclose(f) != 0)
		fail("cannot write %s", path);
}

/* out_def.h: NAME_SIZE, NAME_FROM and NAME_UNPACKED of each table */
static void
writedef(void)
{
	const char *dot = strrchr(P.outFile, '.'), *slash = strrchr(P.outFile, '/');
	size_t stem = dot != NULL && (slash == NULL || dot > slash) ? (size_t)(dot - P.outFile) : strlen(P.outFile);
	char *path = xmalloc(stem + 7), name[256];
	int i, k;

	outLen = 0;
	add("// %s: the size of each table, and the unpacked data that it has\n#pragma once\n", P.outFile);
	for(i = 0; i < ntables; i++){
		for(k = 0; Tables[i].name[k]; k++)
			name[k] = (char)toupper((unsigned char)Tables[i].name[k]);
		name[k] = 0;
		add("\n#define %s_SIZE\t0x%04X\n#define %s_FROM\t0x%04X\n#define %s_UNPACKED\t0x%04X\n", name,
			(unsigned)Tables[i].len, name, (unsigned)Tables[i].from, name, (unsigned)Tables[i].unpacked);
	}
	sprintf(path, "%.*s_def.h", (int)stem, P.outFile);
	writefile(path, outData, outLen);
	free(path);
}

static void
writetables(void)
{
	int i;

	if(!P.bin){
		writefile(P.outFile, outData, outLen);
		return;
	}
	if(ntables == 1){
		writefile(P.outFile, Tables[0].data, Tables[0].len);
		return;
	}
	/* out.bin: out_palette.bin, out_Names.bin, out_0.bin... */
	for(i = 0; i < ntables; i++){
		const char *suffix = Tables[i].name + strlen(P.tabName);
		size_t stem = strlen(P.outFile) - 4;
		char *path = xmalloc(stem + strlen(suffix) + 5);

		sprintf(path, "%.*s%s.bin", (int)stem, P.outFile, suffix);
		writefile(path, Tables[i].data, Tables[i].len);
		free(path);
	}
}

static void
writeout(void)
{
	writetables();
	if(P.tabdef)
		writedef();
}

/*
 * Colors
 */
static u32
color9(u32 c)
{
	return (c & 0x00E0E0E0UL) | 0x00101010UL;
}

/* the first color of the palette for the pixels: 0 is for the transparent ones */
static int
firstcolor(void)
{
	return P.palOffset == 0 && P.bUseTrans ? 1 : P.palOffset;
}

static int
distance(u32 a, u32 b)
{
	return abs((int)(a >> 16 & 0xFF) - (int)(b >> 16 & 0xFF)) + abs((int)(a >> 8 & 0xFF) - (int)(b >> 8 & 0xFF)) +
		abs((int)(a & 0xFF) - (int)(b & 0xFF));
}

static const u32 *palette(void);

static u8
nearest(u32 color)
{
	const u32 *pal = palette();
	int i, best = 0, bestw = 256 * 4;

	for(i = firstcolor(); i < P.palOffset + P.palOutCount; i++){
		int w = distance(pal[i], color);

		if(w < bestw){
			bestw = w;
			best = i;
		}
	}
	return (u8)best;
}

static u8
colorindex(u32 rgb, u32 transRGB)
{
	return P.bUseTrans && rgb == transRGB ? 0 : nearest(rgb);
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
	return P.palType == PalInput || P.palType == PalCustom ? CustomPalette : P.palType == PalMSX2 ? PaletteMSX2 : PaletteMSX;
}

/* a color with the bits of the palette: 3 for each component, or 5 */
static u32
palettecolor(u32 c)
{
	return P.pal24 ? (c & 0xF8F8F8UL) | (c >> 5 & 0x070707UL) : 0xFFFFFF & color9(c);
}

/*
 * The palette of an image: its colors if they are not more than n, or else the
 * n that change the image the least (k-means, from the colors that are the
 * farthest from the others)
 */
struct Color { u32 rgb; int count, near; };

static int
square(u32 a, u32 b)
{
	int r = (int)(a >> 16 & 0xFF) - (int)(b >> 16 & 0xFF), g = (int)(a >> 8 & 0xFF) - (int)(b >> 8 & 0xFF),
		l = (int)(a & 0xFF) - (int)(b & 0xFF);

	return r * r + g * g + l * l;
}

/* the nearest of n colors for each color of the image; returns the error, and
 * in worst the color with the largest one */
static double
assign(struct Color *c, int nc, const u32 *pal, int n, int *worst)
{
	double total = 0, most = -1;
	int i, k;

	for(i = 0; i < nc; i++){
		int best = 0x7FFFFFFF;

		for(k = 0; k < n; k++){
			int d = square(c[i].rgb, pal[k]);

			if(d < best){
				best = d;
				c[i].near = k;
			}
		}
		total += (double)best * c[i].count;
		if((double)best * c[i].count > most){
			most = (double)best * c[i].count;
			*worst = i;
		}
	}
	return total;
}

static struct Color *colors;
static int ncolors;

/* count the colors of an image, or of one more */
static void
countcolors(const u32 *raw, size_t pixels)
{
	static short where[32768];
	struct Color *c;
	int nc;
	size_t p;

	if(colors == NULL){
		colors = xmalloc(32768 * sizeof *colors);
		memset(where, -1, sizeof where);
		ncolors = 0;
	}
	c = colors;
	nc = ncolors;
	for(p = 0; p < pixels; p++){
		u32 rgb = 0xFFFFFF & raw[p];
		int key;

		if(P.bUseTrans && rgb == P.transColor)
			continue;
		rgb = palettecolor(rgb);
		key = (int)((rgb >> 9 & 0x7C00) | (rgb >> 6 & 0x3E0) | (rgb >> 3 & 0x1F));
		if(where[key] < 0){
			where[key] = (short)nc;
			c[nc].rgb = rgb;
			c[nc++].count = 0;
		}
		c[where[key]].count++;
	}
	ncolors = nc;
}

static void
makepalette(void)
{
	struct Color *c = colors;
	int nc = ncolors, n = P.palOffset + P.palOutCount - firstcolor(), i, k, turn, worst = 0;
	u32 pal[64], *out = CustomPalette + firstcolor();
	double least = 0;

	colors = NULL;
	for(i = 0; i < 64; i++)
		pal[i] = 0;
	if(nc <= n){
		for(i = 0; i < nc; i++)
			out[i] = c[i].rgb;
		free(c);
		return;
	}
	for(i = 0; i < nc; i++)
		if(c[i].count > c[worst].count)
			worst = i;
	for(k = 0; k < n; k++){
		pal[k] = c[worst].rgb;
		assign(c, nc, pal, k + 1, &worst);
	}
	for(turn = 0; turn < 40; turn++){
		static double sum[64][4];
		double e = assign(c, nc, pal, n, &worst);
		int same = 1;

		if(turn == 0 || e < least){
			least = e;
			for(k = 0; k < n; k++)
				out[k] = pal[k];
		}
		memset(sum, 0, sizeof sum);
		for(i = 0; i < nc; i++){
			double *s = sum[c[i].near];

			s[0] += (double)(c[i].rgb >> 16 & 0xFF) * c[i].count;
			s[1] += (double)(c[i].rgb >> 8 & 0xFF) * c[i].count;
			s[2] += (double)(c[i].rgb & 0xFF) * c[i].count;
			s[3] += c[i].count;
		}
		for(k = 0; k < n; k++){
			u32 rgb = pal[k];

			if(sum[k][3] > 0)
				rgb = palettecolor((u32)(sum[k][0] / sum[k][3] + 0.5) << 16 | (u32)(sum[k][1] / sum[k][3] + 0.5) << 8 |
					(u32)(sum[k][2] / sum[k][3] + 0.5));
			/* two equal ones: one goes to the color with the largest error */
			for(i = 0; i < k; i++)
				if(pal[i] == rgb)
					break;
			if(i < k || sum[k][3] == 0){
				rgb = c[worst].rgb;
				worst = (worst + 1) % nc;
			}
			if(rgb != pal[k])
				same = 0;
			pal[k] = rgb;
		}
		if(same)
			break;
	}
	free(c);
}

/* the colors given or made */
static void
preparepalette(const u32 *raw, int imageX, int imageY)
{
	int i;

	if(P.palType == PalInput)
		for(i = 0; i < P.palInCount; i++)
			CustomPalette[i] = palettecolor(P.palInput[i]);
	else if(P.palType == PalCustom){
		if(raw != NULL)
			countcolors(raw, (size_t)imageX * imageY);
		makepalette();
	}
}

static void
exportpalette(void)
{
	int i, comp = P.comp, split = P.split;
	char b[64];

	if(P.palType != PalCustom)
		return;
	P.comp = -1;
	P.split = 0;
	tablebegin("_palette", P.pal24 ? "Palette | Format: [x:3|R:5] [x:3|G:5] [x:3|B:5] (V9990)" :
		"Palette | Format: [x|R:3|x|B:3] [x:5|G:3] (V9938)");
	for(i = P.pal16 ? 0 : P.palOffset; i < P.palOffset + P.palOutCount; i++){
		int r = (int)(CustomPalette[i] >> 16 & 0xFF), g = (int)(CustomPalette[i] >> 8 & 0xFF), l = (int)(CustomPalette[i] & 0xFF);

		linebegin();
		if(P.pal24){
			byte1((u8)(r >> 3));
			byte1((u8)(g >> 3));
			byte1((u8)(l >> 3));
		}else{
			byte1((u8)(r >> 5 << 4 | l >> 5));
			byte1((u8)(g >> 5));
		}
		sprintf(b, "[%2i] #%06lX", i, CustomPalette[i]);
		lineend(b);
	}
	tableend("");
	P.comp = comp;
	P.split = split;
}

/*
 * YJK (SCREEN 10 to 12) and YUV (V9990): 4 pixels have the same two color
 * values, and a brightness each
 *   [Y:5|K low:3] [Y:5|K high:3] [Y:5|J low:3] [Y:5|J high:3]
 * with a palette: [Y:4|0|...], or [color:4|1|...]
 * YUV is the same with the green and the blue swapped
 */
static int
clamp(int v, int min, int max)
{
	return v < min ? min : v > max ? max : v;
}

static void
components(u32 rgb, int yuv, double *c)
{
	c[0] = (rgb >> 16 & 0xFF) * 31 / 255.0;
	c[1] = (rgb >> (yuv ? 0 : 8) & 0xFF) * 31 / 255.0;
	c[2] = (rgb >> (yuv ? 8 : 0) & 0xFF) * 31 / 255.0;
}

static double
error3(const double *a, const double *b)
{
	double x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];

	return x * x + y * y + z * z;
}

static void
encodeyjk(const u32 *rgb, u32 transRGB, u8 *out)
{
	int yuv = P.color == ColorYUV || P.color == ColorYUVP, yae = P.color == ColorYJKP || P.color == ColorYUVP;
	int p, i, n = 0, j0, k0, dj, dk, bestJ = 0, bestK = 0, bestY[4] = { 0 }, index[4] = { 0 }, trans[4], usepal[4] = { 0 };
	double src[4][3], palerr[4], avg[3] = { 0 }, y0, best = 1e30;

	for(p = 0; p < 4; p++){
		components(rgb[p], yuv, src[p]);
		trans[p] = P.bUseTrans && rgb[p] == transRGB;
		palerr[p] = 1e30;
		if(trans[p])
			continue;
		if(yae)
			for(i = firstcolor(); i < P.palOffset + P.palOutCount; i++){
				double c[3], e;

				components(palette()[i], yuv, c);
				e = error3(src[p], c);
				if(e < palerr[p]){
					palerr[p] = e;
					index[p] = i;
				}
			}
		for(i = 0; i < 3; i++)
			avg[i] += src[p][i];
		n++;
	}
	memset(out, 0, 4);
	if(n == 0)
		return;
	y0 = (avg[2] / 2 + avg[0] / 4 + avg[1] / 8) / n;
	j0 = (int)(avg[0] / n - y0 + 100.5) - 100;
	k0 = (int)(avg[1] / n - y0 + 100.5) - 100;
	for(dj = -3; dj <= 3; dj++)
		for(dk = -3; dk <= 3; dk++){
			int j = clamp(j0 + dj, -32, 31), k = clamp(k0 + dk, -32, 31), y[4] = { 0 }, use[4] = { 0 };
			double total = 0;

			for(p = 0; p < 4 && total < best; p++){
				double least = 1e30;
				int v;

				if(trans[p])
					continue;
				for(v = 0; v < 32; v += 1 + yae){
					double c[3], e;

					c[0] = clamp(v + j, 0, 31);
					c[1] = clamp(v + k, 0, 31);
					c[2] = clamp((5 * v - 2 * j - k + 2 + 400) / 4 - 100, 0, 31);
					e = error3(src[p], c);
					if(e < least){
						least = e;
						y[p] = v;
					}
				}
				use[p] = palerr[p] < least;
				total += use[p] ? palerr[p] : least;
			}
			if(total < best){
				best = total;
				bestJ = j;
				bestK = k;
				memcpy(bestY, y, sizeof y);
				memcpy(usepal, use, sizeof use);
			}
		}
	for(p = 0; p < 4; p++){
		int v = p < 2 ? bestK : bestJ;

		out[p] = (u8)(p & 1 ? v >> 3 & 7 : v & 7);
		if(!yae)
			out[p] |= (u8)(bestY[p] << 3);
		else if(trans[p] || usepal[p])
			out[p] |= (u8)(index[p] << 4 | 8);
		else
			out[p] |= (u8)(bestY[p] >> 1 << 4);
	}
}

/* the area of the image with these pixels */
static void
checkarea(int x, int y, int sx, int sy, int imageX, int imageY)
{
	if(x < 0 || y < 0 || sx <= 0 || sy <= 0 || x + sx > imageX || y + sy > imageY)
		fail("%i,%i (%ix%i) is outside the image, of %ix%i", x, y, sx, sy, imageX, imageY);
}

/*
 * Bitmap
 */
/* a line of sizeX pixels in the format of -color */
static void
bitmapline(const u32 *line, u32 transRGB, u32 black)
{
	u8 byte = 0, c;
	int i;

	for(i = 0; i < P.sizeX; i++){
		u32 rgb = line[i];

		switch(P.color){
		case ColorRGB16:{
			u16 c16 = grb16(rgb, P.bUseTrans, transRGB);

			byte1((u8)(c16 & 0xFF));
			byte1((u8)(c16 >> 8));
			break;
		}
		case ColorRGB8:
			byte1(grb8(rgb, P.bUseTrans, transRGB));
			break;
		case ColorP6:
			byte1(colorindex(rgb, transRGB));
			break;
		case ColorP4:
			c = colorindex(rgb, transRGB) & 0x0F;
			byte |= (i & 1) == 0 ? (u8)(c << 4) : c;
			if((i & 1) == 1 || i == P.sizeX - 1){
				byte1(byte);
				byte = 0;
			}
			break;
		case ColorP2:
			c = colorindex(rgb, transRGB) & 0x03;
			byte |= (u8)(c << (6 - 2 * (i & 3)));
			if((i & 3) == 3 || i == P.sizeX - 1){
				byte1(byte);
				byte = 0;
			}
			break;
		case ColorP1:
			if(P.bUseTrans ? rgb != transRGB : rgb != black)
				byte |= (u8)(1 << (7 - (i & 7)));
			if((i & 7) == 7 || i == P.sizeX - 1){
				bits8(byte);
				byte = 0;
			}
			break;
		default:
			if(i % 4 == 0){
				u8 out[4];
				int p;

				encodeyjk(line + i, transRGB, out);
				for(p = 0; p < 4; p++)
					byte1(out[p]);
			}
		}
	}
}

/* the colors of the image, and the ones that bitmapline() needs */
static void
bitmapcolors(u32 *raw, size_t pixels, u32 *transRGB, u32 *black)
{
	int full = P.pal24 || P.color == ColorRGB16 || P.color >= ColorYJK;
	size_t k;

	*transRGB = full ? P.transColor : 0xFFFFFF & color9(P.transColor);
	*black = full ? 0 : 0xFFFFFF & color9(0);
	for(k = 0; k < pixels; k++)
		raw[k] = 0xFFFFFF & (full ? raw[k] : color9(raw[k]));
}

static void
exportbitmap(u32 *raw, int imageX, int imageY)
{
	u32 transRGB, black;
	int nx, ny, j;
	char b[64];

	if(Colors[P.color].pal)
		preparepalette(raw, imageX, imageY);
	bitmapcolors(raw, (size_t)imageX * imageY, &transRGB, &black);
	if(P.sizeX == 0 || P.sizeY == 0){
		P.posX = P.posY = 0;
		P.sizeX = imageX;
		P.sizeY = imageY;
		P.numX = P.numY = 1;
	}
	if(P.color >= ColorYJK && P.sizeX % 4 != 0)
		fail("-color %s needs a width that is a multiple of 4, not %i", Colors[P.color].name, P.sizeX);

	header();
	tablebegin("", "Data table");
	for(ny = 0; ny < P.numY; ny++)
		for(nx = 0; nx < P.numX; nx++){
			int x0 = P.posX + nx * (P.sizeX + P.gapX), y0 = P.posY + ny * (P.sizeY + P.gapY);

			checkarea(x0, y0, P.sizeX, P.sizeY, imageX, imageY);
			spriteheader(nx + ny * P.numX);
			for(j = 0; j < P.sizeY; j++){
				linebegin();
				unit();
				bitmapline(raw + (size_t)(y0 + j) * imageX + x0, transRGB, black);
				lineend("");
			}
		}
	sprintf(b, "Total size : %lu bytes", TotalBytes);
	tableend(b);
	exportpalette();
}

/*
 * Video: a frame is a block of the image, or of the images with a number
 */

/* the image i of a name with %d or %04d; NULL: there is none */
static u32 *
loadframes(int i, int *w, int *h)
{
	const char *p = strchr(P.inFile, '%'), *q;
	char *path;
	int digits = 0, zeros;
	u32 *raw;
	FILE *f;

	if(p == NULL)
		return i == 0 ? loadpng(P.inFile, w, h) : NULL;
	zeros = p[1] == '0';
	for(q = p + 1; *q >= '0' && *q <= '9'; q++)
		digits = digits * 10 + *q - '0';
	if(*q != 'd' || strchr(q, '%') != NULL || digits > 9)
		fail("%s: the number is %%d or %%04d", P.inFile);
	path = xmalloc(strlen(P.inFile) + 32);
	sprintf(path, zeros ? "%.*s%0*d%s" : "%.*s%*d%s", (int)(p - P.inFile), P.inFile, zeros || digits > 1 ? digits : 1, i, q + 1);
	f = fopen(path, "rb");
	if(f == NULL){
		free(path);
		return NULL;
	}
	fclose(f);
	raw = loadpng(path, w, h);
	free(path);
	return raw;
}

/* the frames of an image: their colors are counted, or they are encoded */
static void
eachframe(u32 *raw, int imageX, int imageY, int count)
{
	u32 transRGB = 0, black = 0;
	int nx, ny, j;

	if(P.sizeX == 0 || P.sizeY == 0){
		P.sizeX = imageX;
		P.sizeY = imageY;
	}
	if(!count)
		bitmapcolors(raw, (size_t)imageX * imageY, &transRGB, &black);
	for(ny = 0; ny < P.numY; ny++)
		for(nx = 0; nx < P.numX; nx++){
			int x0 = P.posX + nx * (P.sizeX + P.gapX), y0 = P.posY + ny * (P.sizeY + P.gapY);

			checkarea(x0, y0, P.sizeX, P.sizeY, imageX, imageY);
			nbytes = 0;
			outLen = 0;
			for(j = 0; j < P.sizeY; j++){
				const u32 *line = raw + (size_t)(y0 + j) * imageX + x0;

				if(count)
					countcolors(line, P.sizeX);
				else
					bitmapline(line, transRGB, black);
			}
			if(!count)
				mgv_frame(bytes);
		}
}

static void
exportvideo(void)
{
	static const int bpps[] = { 0, 0x00, 0x40, 0, 0x80, 0, 0, 0, 0xC0 };
	int w, h, i, first, pass, line, len, bpc = Colors[P.color].bpc;
	MgvStats stats;
	char b[128];
	u8 *data;
	u32 *raw;

	first = 0;
	raw = loadframes(0, &w, &h);
	if(raw == NULL)
		raw = loadframes(first = 1, &w, &h);
	if(raw == NULL)
		fail("%s: no image 0 or 1", P.inFile);
	for(pass = P.palType == PalCustom && Colors[P.color].pal ? 0 : 1; pass < 2; pass++){
		if(pass == 1 && Colors[P.color].pal)
			preparepalette(NULL, 0, 0);
		if(P.sizeX == 0 || P.sizeY == 0){
			P.sizeX = w;
			P.sizeY = h;
		}
		if(pass == 1){
			line = P.sizeX * bpc / 8;
			if((P.sizeX != 256 && P.sizeX != 512) || (line != 128 && line != 256))
				fail("-mode mgv: the lines have 256 pixels, or 512 with -color p2 and p4; not %i", P.sizeX);
			if(P.sizeY > 212)
				fail("-mode mgv: at most 212 lines, not %i", P.sizeY);
			P.mgv.image = bpps[bpc] | (P.sizeX == 512 ? 0x20 : 0) | (P.color == ColorYJK ? 6 : P.color == ColorYJKP ? 5 : 4);
			P.mgv.width = P.sizeX;
			P.mgv.height = P.sizeY;
			mgv_begin(&P.mgv, line * P.sizeY);
			if(Colors[P.color].pal){
				u8 table[32];
				int from = P.pal16 ? 0 : P.palOffset, num = P.palOffset + P.palOutCount - from;

				for(i = 0; i < num; i++){
					u32 c = palette()[from + i];

					table[i * 2] = (u8)((c >> 21 & 7) << 4 | (c >> 5 & 7));
					table[i * 2 + 1] = (u8)(c >> 13 & 7);
				}
				mgv_palette(table, from, num);
			}
		}
		for(i = first; ; i++){
			if(raw == NULL && (raw = loadframes(i, &w, &h)) == NULL)
				break;
			eachframe(raw, w, h, pass == 0);
			free(raw);
			raw = NULL;
		}
	}
	data = mgv_end(&len, &stats);

	outLen = 0;
	TotalBytes = 0;
	header();
	tablebegin("", "MGV video");
	sprintf(b, "%i frames, %i segments", stats.frames, stats.segments);
	comment(b);
	for(i = 0; i < len; i++){
		if(i % 16 == 0)
			linebegin();
		byte1(data[i]);
		if(i % 16 == 15 || i == len - 1)
			add("\n");
	}
	sprintf(b, "Total size : %lu bytes", TotalBytes);
	tableend(b);
	printf("%s: %i frames, %i bytes, %i segments; the slowest frame takes %.0f%% of its time\n", P.tabName, stats.frames, stats.bytes,
		stats.segments, stats.worst);
	if(stats.slow)
		printf("%s: %i frame(s) need more than the %i%% of -load: they can last longer (-frameskip, or fewer lines)\n", P.tabName, stats.slow, P.mgv.load);
}

/*
 * Tiles: the area of the options, in tiles of 8x8 pixels
 */
static int tilesX, tilesY;

static void
tilearea(const u32 *raw, int imageX, int imageY)
{
	if(P.sizeX == 0 || P.sizeY == 0){
		P.sizeX = imageX - P.posX;
		P.sizeY = imageY - P.posY;
	}
	if(P.sizeX % 8 != 0 || P.sizeY % 8 != 0)
		fail("the size must be a multiple of 8 pixels, not %ix%i", P.sizeX, P.sizeY);
	if(P.numX != 1 || P.numY != 1 || P.nlayers)
		fail("-num and -l are for the modes bmp and sprt");
	checkarea(P.posX, P.posY, P.sizeX, P.sizeY, imageX, imageY);
	tilesX = P.sizeX / 8;
	tilesY = P.sizeY / 8;
	preparepalette(raw, imageX, imageY);
}

static u8
tilename(int n)
{
	if(n + P.offset > 255)
		fail("more than 256 tiles%s", P.banks == 1 && P.mode == ModeGM2 ? " (-tiles3banks: 256 for each 8 rows)" : "");
	return (u8)(n + P.offset);
}

/* the bank of a row of tiles: each third of the screen has its patterns and
 * its colors */
static int
rowbank(int row)
{
	return P.banks == 1 ? 0 : row / 8 > 2 ? 2 : row / 8;
}

static void
exportnames(const u8 *names)
{
	int x, y;

	tablebegin("_Names", "Names table");
	for(y = 0; y < tilesY; y++){
		linebegin();
		unit();
		for(x = 0; x < tilesX; x++)
			byte1(names[y * tilesX + x]);
		lineend("");
	}
	tableend("");
}

/* 8 bytes for each tile: patterns with their points, or one line for a tile */
static void
exporttiles(const char *suffix, const char *c, const u8 *data, int num, int points)
{
	int i, j;
	char b[64];

	tablebegin(suffix, c);
	for(i = 0; i < num; i++){
		sprintf(b, "Tile[%i] (offset:%i)", i + P.offset, i * 8);
		comment(b);
		unit();
		if(!points)
			linebegin();
		for(j = 0; j < 8; j++){
			if(points){
				linebegin();
				bits8(data[i * 8 + j]);
				lineend("");
			}else
				byte1(data[i * 8 + j]);
		}
		if(!points)
			lineend("");
	}
	tableend("");
}

/* the pattern and the colors (high: the points that are set) of 8 pixels: the
 * two colors with the smallest error. Returns if there were more than two */
static int
twocolors(const u32 *px, u8 *pattern, u8 *color)
{
	const u32 *pal = palette();
	int index[8], i, a, b, first = firstcolor(), end = P.palOffset + P.palOutCount, best = 0x7FFFFFFF, c0, c1, num = 1;

	for(i = 0; i < 8; i++)
		index[i] = colorindex(px[i], P.transColor);
	c0 = c1 = index[0];
	for(i = 1; i < 8; i++)
		if(index[i] != c0 && index[i] != c1){
			if(num++ == 1)
				c1 = index[i];
		}
	if(num > 2)
		for(a = 0; a < end; a++){
			if(a > 0 && a < first)
				continue;
			for(b = a + 1; b < end; b++){
				int e = 0;

				if(b < first)
					continue;
				for(i = 0; i < 8 && e < best; i++)
					if(index[i] == 0 && first > 0)
						e += a == 0 ? 0 : 0x10000;
					else{
						int ea = a == 0 && first > 0 ? 0x10000 : distance(px[i], pal[a]), eb = distance(px[i], pal[b]);

						e += ea < eb ? ea : eb;
					}
				if(e < best){
					best = e;
					c0 = a;
					c1 = b;
				}
			}
		}
	if(c0 > c1){
		i = c0;
		c0 = c1;
		c1 = i;
	}
	*pattern = 0;
	*color = (u8)(c1 << 4 | c0);
	for(i = 0; i < 8; i++){
		int set = index[i] == c1;

		if(num > 2 && (index[i] != 0 || first == 0))
			set = (c0 == 0 && first > 0) || distance(px[i], pal[c1]) < distance(px[i], pal[c0]);
		if(set && c0 != c1)
			*pattern |= (u8)(0x80 >> i);
	}
	return num > 2;
}

static void
exportgm2(const u32 *raw, int imageX, int imageY)
{
	static u8 patterns[3][256 * 8], colors[3][256 * 8];
	int num[3] = { 0 }, x, y, j, b, lines = 0;
	u8 *names;
	char suffix[32], c[64];

	tilearea(raw, imageX, imageY);
	names = xmalloc((size_t)tilesX * tilesY);
	for(y = 0; y < tilesY; y++)
		for(x = 0; x < tilesX; x++){
			u8 p[8], q[8];
			int n;

			b = rowbank(y);
			for(j = 0; j < 8; j++){
				u32 px[8];
				int i;

				for(i = 0; i < 8; i++)
					px[i] = 0xFFFFFF & raw[(size_t)(P.posY + y * 8 + j) * imageX + P.posX + x * 8 + i];
				lines += twocolors(px, &p[j], &q[j]);
			}
			for(n = P.unique ? num[b] : 0; n < num[b]; n++)
				if(memcmp(patterns[b] + n * 8, p, 8) == 0 && memcmp(colors[b] + n * 8, q, 8) == 0)
					break;
			names[y * tilesX + x] = tilename(n);
			if(n == num[b]){
				memcpy(patterns[b] + n * 8, p, 8);
				memcpy(colors[b] + n * 8, q, 8);
				num[b]++;
			}
		}
	if(lines)
		printf("%s: %i lines of 8 pixels with more than 2 colors: the nearest 2 are used\n", P.inFile, lines);

	header();
	exportnames(names);
	for(b = 0; b < P.banks && b * 8 < tilesY; b++){
		sprintf(suffix, P.banks == 1 ? "_Patterns" : "_Patterns%i", b);
		sprintf(c, P.banks == 1 ? "Patterns table" : "Patterns table (bank %i)", b);
		exporttiles(suffix, c, patterns[b], num[b], 1);
	}
	for(b = 0; b < P.banks && b * 8 < tilesY; b++){
		sprintf(suffix, P.banks == 1 ? "_Colors" : "_Colors%i", b);
		sprintf(c, P.banks == 1 ? "Colors table" : "Colors table (bank %i)", b);
		exporttiles(suffix, c, colors[b], num[b], 0);
	}
	exportpalette();
	free(names);
}

/*
 * GM2i: two frames, each with two colors for a line of 8 pixels. A pixel has
 * the color between the ones of the two frames: up to 4 in a line
 */
static void
twoframes(const u32 *px, u8 *out)
{
	static int error[8][16 * 16];
	const u32 *pal = palette();
	int first = firstcolor(), end = P.palOffset + P.palOutCount, a0, a1, b0, b1, i, best = 0x7FFFFFFF, best4[4] = { 0 };

	for(a0 = first; a0 < end; a0++)
		for(b0 = first; b0 < end; b0++){
			/* the mean of each component */
			u32 mix = (pal[a0] & pal[b0]) + ((pal[a0] ^ pal[b0]) >> 1 & 0x7F7F7F);

			for(i = 0; i < 8; i++)
				error[i][a0 * 16 + b0] = square(px[i], mix);
		}
	/* the frames can be swapped: the pair of the second is not before the first */
	for(a1 = first; a1 < end; a1++)
		for(a0 = a1; a0 < end; a0++)
			for(b1 = a1; b1 < end; b1++)
				for(b0 = b1 == a1 ? a0 : b1; b0 < end; b0++){
					int e = 0;

					for(i = 0; i < 8 && e < best; i++){
						const int *r1 = error[i] + a1 * 16, *r0 = error[i] + a0 * 16;
						int m = r1[b1];

						if(r1[b0] < m) m = r1[b0];
						if(r0[b1] < m) m = r0[b1];
						if(r0[b0] < m) m = r0[b0];
						e += m;
					}
					if(e < best){
						best = e;
						best4[0] = a1;
						best4[1] = a0;
						best4[2] = b1;
						best4[3] = b0;
					}
				}
	out[0] = out[2] = 0;
	out[1] = (u8)(best4[0] << 4 | best4[1]);
	out[3] = (u8)(best4[2] << 4 | best4[3]);
	for(i = 0; i < 8; i++){
		int k, m = 0;

		for(k = 1; k < 4; k++)
			if(error[i][best4[k >> 1] * 16 + best4[2 + (k & 1)]] < error[i][best4[m >> 1] * 16 + best4[2 + (m & 1)]])
				m = k;
		if(!(m & 2))
			out[0] |= (u8)(0x80 >> i);
		if(!(m & 1))
			out[2] |= (u8)(0x80 >> i);
	}
}

static void
exportgm2i(const u32 *raw, int imageX, int imageY)
{
	static const char *const suffix[4] = { "_pattern1", "_color1", "_pattern2", "_color2" };
	static const char *const text[4] = { "Frame 1 pattern data", "Frame 1 color data", "Frame 2 pattern data", "Frame 2 color data" };
	u8 *data[4], *names;
	int x, y, j, k, num;

	P.banks = 3;
	tilearea(raw, imageX, imageY);
	num = tilesX * tilesY;
	names = xmalloc(num);
	for(k = 0; k < 4; k++)
		data[k] = xmalloc(num * 8);
	for(y = 0; y < tilesY; y++)
		for(x = 0; x < tilesX; x++){
			/* every tile is new, from the first of its bank */
			names[y * tilesX + x] = tilename((y - rowbank(y) * 8) * tilesX + x);
			for(j = 0; j < 8; j++){
				static u32 last[8];
				static u8 out[4];
				static int have;
				u32 px[8];

				for(k = 0; k < 8; k++)
					px[k] = 0xFFFFFF & raw[(size_t)(P.posY + y * 8 + j) * imageX + P.posX + x * 8 + k];
				if(!have || memcmp(px, last, sizeof px) != 0){
					twoframes(px, out);
					memcpy(last, px, sizeof px);
					have = 1;
				}
				for(k = 0; k < 4; k++)
					data[k][(y * tilesX + x) * 8 + j] = out[k];
			}
		}
	header();
	exportnames(names);
	for(k = 0; k < 4; k++)
		exporttiles(suffix[k], text[k], data[k], num, (k & 1) == 0);
	exportpalette();
	for(k = 0; k < 4; k++)
		free(data[k]);
	free(names);
}

/*
 * Multicolor (SCREEN 3): blocks of 4x4 pixels with one color, the most used
 * one. A pattern has the blocks of 4 rows of tiles, 2 bytes for each
 */
static void
exportmc(const u32 *raw, int imageX, int imageY)
{
	u8 *names, *patterns;
	int x, y, bx, by, i, j, num;

	tilearea(raw, imageX, imageY);
	num = (tilesY + 3) / 4 * tilesX;
	names = xmalloc(tilesX * tilesY);
	patterns = xmalloc(num * 8);
	memset(patterns, 0, num * 8);
	for(y = 0; y < tilesY; y++)
		for(x = 0; x < tilesX; x++){
			int n = y / 4 * tilesX + x;

			names[y * tilesX + x] = tilename(n);
			for(by = 0; by < 2; by++)
				for(bx = 0; bx < 2; bx++){
					int count[16] = { 0 }, best = 0;

					for(j = 0; j < 4; j++)
						for(i = 0; i < 4; i++)
							count[colorindex(0xFFFFFF & raw[(size_t)(P.posY + y * 8 + by * 4 + j) * imageX +
								P.posX + x * 8 + bx * 4 + i], P.transColor) & 15]++;
					for(i = 1; i < 16; i++)
						if(count[i] > count[best])
							best = i;
					patterns[n * 8 + y % 4 * 2 + by] |= (u8)(bx ? best : best << 4);
				}
		}
	header();
	exportnames(names);
	exporttiles("_Patterns", "Patterns table", patterns, num, 0);
	exportpalette();
	free(names);
	free(patterns);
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
	tablebegin("", "Sprites table");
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

						unit();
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
	P.color = -1;
	P.palType = PalMSX1;
	P.palOutCount = -1;
	P.palOffset = -1;
	P.banks = 1;
	P.comp = -1;
	P.bTitle = P.bDate = 1;
	P.mgv.head = MgvHeadFull;
	P.mgv.seg = 16384;
	P.mgv.skip = 6;
	P.mgv.freq = 60;
	P.mgv.load = 85;
	for(i = 2; i < argc; i++){
		const char *a = argv[i];

		if(a[0] == '-' && a[1] == '-')
			a++;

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
			{
				int m;

				for(m = 0; m < COUNT(Screens) && strcmp(argv[i], Screens[m].name) != 0; m++)
					;
				if(m == COUNT(Screens))
					fail("-mode %s not supported", argv[i]);
				P.mode = Screens[m].mode;
				if(Screens[m].color >= 0)
					P.color = Screens[m].color;
			}
		}else if(strcmp(a, "-pos") == 0 || strcmp(a, "-size") == 0 || strcmp(a, "-num") == 0 || strcmp(a, "-gap") == 0){
			int *v = a[1] == 'p' ? &P.posX : a[1] == 's' ? &P.sizeX : a[1] == 'n' ? &P.numX : &P.gapX;

			NEED(2);
			v[0] = (int)value(argv[++i]);
			v[1] = (int)value(argv[++i]);
		}else if(strcmp(a, "-bpc") == 0){
			NEED(1);
			P.bpc = (int)value(argv[++i]);
			for(P.color = ColorP1; P.color < ColorYJK; P.color++)
				if(Colors[P.color].bpc == P.bpc && P.color != ColorP6)
					break;
			if(P.color == ColorYJK)
				fail("-bpc %i not supported", P.bpc);
		}else if(strcmp(a, "-color") == 0){
			NEED(1);
			i++;
			for(P.color = 0; P.color < COUNT(Colors) && strcmp(argv[i], Colors[P.color].name) != 0; P.color++)
				;
			if(P.color == COUNT(Colors))
				fail("-color %s not supported", argv[i]);
		}else if(strcmp(a, "-paloff") == 0){
			NEED(1);
			P.palOffset = (int)value(argv[++i]);
		}else if(strcmp(a, "-palcount") == 0){
			NEED(1);
			P.palOutCount = (int)value(argv[++i]);
		}else if(strcmp(a, "-pal24") == 0)
			P.pal24 = 1;
		else if(strcmp(a, "-pal16") == 0)
			P.pal16 = 1;
		else if(strcmp(a, "-tabdef") == 0)
			P.tabdef = 1;
		else if(strcmp(a, "-tiles3banks") == 0 || strcmp(a, "-tiles3Banks") == 0)
			P.banks = 3;
		else if(strcmp(a, "-tilesunique") == 0 || strcmp(a, "-tilesUnique") == 0)
			P.unique = 1;
		else if(strcmp(a, "-offset") == 0){
			NEED(1);
			P.offset = (int)value(argv[++i]);
		}else if(strcmp(a, "-compress") == 0){
			NEED(1);
			i++;
			P.comp = pack_find(argv[i]);
			if(P.comp < 0 && strcmp(argv[i], "none") != 0)
				fail("-compress %s not supported", argv[i]);
		}else if(strcmp(a, "-def") == 0){
			NEED(1);
			i++;
			P.pack.def_value = strcmp(argv[i], "auto") == 0 ? -1 : (int)value(argv[i]) & 0xFF;
		}else if(strcmp(a, "-nodef") == 0)
			P.pack.no_def = 1;
		else if(strcmp(a, "-nozero") == 0)
			P.pack.no_zero = 1;
		else if(strcmp(a, "-mask") == 0)
			P.pack.mask = 1;
		else if(strcmp(a, "-incsize") == 0)
			P.pack.with_size = 1;
		else if(strcmp(a, "-quick") == 0)
			P.pack.quick = 1;
		else if(strcmp(a, "-split") == 0){
			NEED(1);
			P.split = (int)value(argv[++i]);
			if(P.split <= 0)
				fail("-split %s: bad size", argv[i]);
		}else if(strcmp(a, "-frameskip") == 0){
			NEED(1);
			P.mgv.skip = (int)value(argv[++i]);
			if(P.mgv.skip < 1 || P.mgv.skip > 15)
				fail("-frameskip: 1 to 15");
		}else if(strcmp(a, "-freq") == 0){
			NEED(1);
			P.mgv.freq = (int)value(argv[++i]);
			if(P.mgv.freq != 50 && P.mgv.freq != 60)
				fail("-freq: 50 or 60");
		}else if(strcmp(a, "-double") == 0)
			P.mgv.twopages = 1;
		else if(strcmp(a, "-loop") == 0)
			P.mgv.loop = 1;
		else if(strcmp(a, "-seg") == 0){
			NEED(1);
			P.mgv.seg = (int)value(argv[++i]);
			if(P.mgv.seg != 0 && P.mgv.seg != 8192 && P.mgv.seg != 16384)
				fail("-seg: 8K, 16K or 0");
		}else if(strcmp(a, "-head") == 0){
			NEED(1);
			i++;
			P.mgv.head = strcmp(argv[i], "none") == 0 ? MgvHeadNone : strcmp(argv[i], "short") == 0 ? MgvHeadShort : MgvHeadFull;
			if(P.mgv.head == MgvHeadFull && strcmp(argv[i], "full") != 0)
				fail("-head %s not supported", argv[i]);
		}else if(strcmp(a, "-load") == 0){
			NEED(1);
			P.mgv.load = (int)value(argv[++i]);
			if(P.mgv.load < 1 || P.mgv.load > 100)
				fail("-load: 1 to 100");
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
			else if(strcmp(argv[i], "custom") == 0)
				P.palType = PalCustom;
			else if(strcmp(argv[i], "input") == 0){
				int j;

				NEED(1);
				P.palType = PalInput;
				P.palInCount = (int)value(argv[++i]);
				if(P.palInCount < 1 || P.palInCount > 64)
					fail("-pal input: 1 to 64 colors");
				NEED(P.palInCount);
				for(j = 0; j < P.palInCount; j++)
					P.palInput[j] = value(argv[++i]);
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
	{
		size_t n = strlen(P.outFile);
		int max;

		P.bin = n > 4 && strcmp(P.outFile + n - 4, ".bin") == 0;
		if(P.mode == ModeMGV){
			if(P.color < 0)
				P.color = ColorP4;
			if(P.color != ColorP2 && P.color != ColorP4 && P.color != ColorRGB8 && P.color != ColorYJK && P.color != ColorYJKP)
				fail("-mode mgv: -color p2, p4, rgb8, yjk or yjkp");
			if(P.comp >= 0 || P.split || P.pal24)
				fail("-mode mgv: no -compress, -split or -pal24");
		}else if(P.mode != ModeBitmap)
			P.color = P.mode == ModeSprite && P.color >= 0 ? P.color : P.mode == ModeSprite ? ColorRGB8 : ColorP4;
		else if(P.color < 0)
			P.color = ColorRGB8;
		P.bpc = Colors[P.color].bpc;
		max = Colors[P.color].pal;
		if(P.palType == PalInput && max && P.palInCount > max)
			fail("-pal input: at most %i colors", max);
		if((P.color == ColorP2 || P.color == ColorP6) && P.palType != PalInput && P.palType != PalCustom)
			fail("-color %s needs -pal input or custom", Colors[P.color].name);
		if(P.palType == PalInput && max)
			max = P.palInCount;
		/* the color 0 is the transparent one, but a palette given has it all */
		if(P.palOffset < 0)
			P.palOffset = P.palType == PalInput ? 0 : 1;
		if(P.palOutCount < 0 && max)
			P.palOutCount = max - P.palOffset;
		if(max && (P.palOffset + P.palOutCount > max || (Colors[P.color].pal && firstcolor() >= P.palOffset + P.palOutCount)))
			fail("a palette of %i colors from %i: the last can be %i", P.palOutCount, P.palOffset, max - 1);
		if(P.pack.no_def && P.pack.def_value)
			fail("-nodef needs the default value 0");
		if(P.split && P.pack.no_zero)
			fail("-nozero cannot be used with -split");
	}

	if(P.mode == ModeMGV){
		exportvideo();
		writeout();
		return 0;
	}
	raw = loadpng(P.inFile, &w, &h);
	switch(P.mode){
	case ModeSprite: exportsprite(raw, w, h); break;
	case ModeGM2: exportgm2(raw, w, h); break;
	case ModeGM2i: exportgm2i(raw, w, h); break;
	case ModeMC: exportmc(raw, w, h); break;
	default: exportbitmap(raw, w, h);
	}
	writeout();
	free(raw);
	return 0;
}
