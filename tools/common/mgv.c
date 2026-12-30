/* mgv: encoder of the MGV videos, format 1.2 (engine/src/mgv/mgv.txt)
 *
 * A frame has the differences from the one that is in the VRAM: skip, fill and
 * copy commands. The commands chosen are the ones with the least decoding
 * time + lambda * bytes: the smallest frame that the player can decode in its
 * time, or the fastest one when there is none (dynamic programming, from the
 * end of the frame). The decoding times are the ones of the loop of
 * engine/src/mgv/mgv_player.c, counted in Z80 cycles with the wait state of
 * the MSX: a change there needs one here. The interruptions are not counted
 * (about 6% of the time with the one of the BIOS): the option load leaves room
 * for them, and for what else the program does.
 *
 * Each frame is decoded again and compared.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mgv.h"

/* Z80 cycles of a frame of the screen */
#define CYCLES50 (228.0 * 313)
#define CYCLES60 (228.0 * 262)

#define LAMBDA_MIN 0.001	/* only to choose between commands of the same time */
#define LAMBDA_MAX 4096.0
#define LAMBDA_STEPS 8

enum { Copy6, Copy8, Copy16, Fill6, Fill8, Fill16, Skip6, Skip8, Skip16, SkipEnd };
enum { AnyData, Unchanged, Identical };

static const struct { int code, head, data, run, max; } Types[] = {
	{ 0x80, 1, 1, AnyData, 63 }, { 0xE2, 2, 1, AnyData, 255 }, { 0xE6, 3, 1, AnyData, 65535 },
	{ 0x40, 2, 0, Identical, 63 }, { 0xE1, 3, 0, Identical, 255 }, { 0xE5, 4, 0, Identical, 65535 },
	{ 0x00, 1, 0, Unchanged, 63 }, { 0xE0, 2, 0, Unchanged, 255 }, { 0xE4, 3, 0, Unchanged, 65535 },
};

struct Command { int type, from, count; };

struct Frame
{
	struct Command *cmd;
	int ncmd, size;
	double time;
};

static MgvOptions Opt;
static MgvStats Stats;
static int Size;		/* of a frame */
static u8 *Page[2];		/* the VRAM of the player */
static int NextPage;
static u8 *Out;
static int OutLen, OutCap;
static int SegStart;
static u8 Palette[34];		/* the end of frame command with colors */
static int PaletteLen;
static double SetVRAM;		/* mgv_set_vram_full */

/* the work of solve() */
static double *Cost;
static unsigned char *Type;
static int *Count, *Same, *Equal, *Queue[9];

static void
die(const char *s)
{
	fprintf(stderr, "mgv: %s\n", s);
	exit(1);
}

static void *
need(size_t n)
{
	void *p = malloc(n ? n : 1);

	if(p == NULL)
		die("out of memory");
	return p;
}

/*
 * Times
 */
static double
timeof(int type, int k)
{
	int lo = k & 0xFF, hi = k >> 8;

	switch(type){
	case Copy6:  return 72 + 23.0 * k;
	case Copy8:  return 274 + 18.0 * k;
	case Copy16: return 291 + (lo ? 149 + 18.0 * lo : 13) + (hi ? 6 + 4772.0 * hi : 0);
	case Fill6:  return 90 + 26.0 * k;
	case Fill8:  return 292 + 17.0 * k;
	case Fill16: return 270 + (lo ? 176 + 17.0 * lo : 13) + (hi ? 31 + 4543.0 * hi : 41);
	/* the ones that cross 256 bytes take longer: the mean of all addresses */
	case Skip6:  return 117 + 47.0 * k / 256;
	case Skip8:  return 164 + 47.0 * k / 256;
	case Skip16: return 266 + SetVRAM;
	}
	return 0;
}

/* the same as a + b * k, for the search */
static void
linear(int type, double *a, double *b)
{
	*a = timeof(type, 0);
	*b = 0;
	switch(type){
	case Copy16: *a = 446; *b = 4772.0 / 256; break;
	case Fill16: break;
	case Skip16: break;
	default: *b = timeof(type, 1) - *a;
	}
}

static int
sizeofcmd(int type, int k)
{
	return Types[type].head + (Types[type].data ? k : 0);
}

/* cycles that a frame has */
static double
budget(void)
{
	return (Opt.freq == 60 ? CYCLES60 : CYCLES50) * Opt.skip * Opt.load / 100;
}

/*
 * The search
 */
static struct Frame
solve(double lambda)
{
	double a[9], b[9];
	int first[9], last[9], n = Size, i, t;
	struct Frame f;

	for(t = 0; t < 9; t++){
		linear(t, &a[t], &b[t]);
		a[t] += lambda * Types[t].head;
		if(Types[t].data)
			b[t] += lambda;
		first[t] = 0;
		last[t] = -1;
	}
	/* Cost[i]: the least for the bytes from i to the end */
	Cost[n] = 0;
	for(i = n - 1; i >= 0; i--){
		double best = 1e300;
		int type = Copy6, count = 1;

		if(Same[i] == n - i){
			best = 0;
			type = SkipEnd;
			count = n - i;
		}
		for(t = 0; t < 9; t++){
			int *q = Queue[t], end, run;
			double c;

			if(t == Fill16){
				/* the whole run */
				if(Equal[i] >= 256){
					end = Equal[i] < 65535 ? Equal[i] : 65535;
					c = timeof(t, end) + lambda * Types[t].head + Cost[i + end];
					if(c < best){
						best = c;
						type = t;
						count = end;
					}
				}
				continue;
			}
			/* the ends of this command, the best one first: a new one
			 * replaces the ones that are farther and not better */
			c = Cost[i + 1] + b[t] * (i + 1);
			while(last[t] >= first[t] && Cost[q[last[t]]] + b[t] * q[last[t]] >= c)
				last[t]--;
			q[++last[t]] = i + 1;
			run = Types[t].run == Unchanged ? Same[i] : Types[t].run == Identical ? Equal[i] : n - i;
			end = i + (run < Types[t].max ? run : Types[t].max);
			while(last[t] >= first[t] && q[first[t]] > end)
				first[t]++;
			if(last[t] < first[t])
				continue;
			c = a[t] + Cost[q[first[t]]] + b[t] * (q[first[t]] - i);
			if(c < best){
				best = c;
				type = t;
				count = q[first[t]] - i;
			}
		}
		Cost[i] = best;
		Type[i] = (unsigned char)type;
		Count[i] = count;
	}

	f.ncmd = 0;
	for(i = 0; i < n && Type[i] != SkipEnd; i += Count[i])
		f.ncmd++;
	f.cmd = need(f.ncmd * sizeof *f.cmd);
	f.time = 388 + SetVRAM + (PaletteLen ? 7 : 0);
	f.size = PaletteLen ? PaletteLen : 1;
	f.ncmd = 0;
	for(i = 0; i < n && Type[i] != SkipEnd; i += Count[i]){
		struct Command *c = &f.cmd[f.ncmd++];

		c->type = Type[i];
		c->from = i;
		c->count = Count[i];
		f.time += timeof(c->type, c->count);
		f.size += sizeofcmd(c->type, c->count);
	}
	return f;
}

static struct Frame
search(const u8 *cur, const u8 *old)
{
	struct Frame best, f;
	double lo = LAMBDA_MIN, hi = LAMBDA_MAX, most = budget();
	int i;

	Same[Size] = Equal[Size] = 0;
	for(i = Size - 1; i >= 0; i--){
		Same[i] = old != NULL && cur[i] == old[i] ? Same[i + 1] + 1 : 0;
		Equal[i] = i + 1 < Size && cur[i] == cur[i + 1] ? Equal[i + 1] + 1 : 1;
	}
	best = solve(lo);
	if(best.time > most)
		return best;
	f = solve(hi);
	if(f.time <= most){
		free(best.cmd);
		return f;
	}
	free(f.cmd);
	for(i = 0; i < LAMBDA_STEPS; i++){
		double mid = sqrt(lo * hi);

		f = solve(mid);
		if(f.time <= most){
			lo = mid;
			if(f.size < best.size){
				free(best.cmd);
				best = f;
				continue;
			}
		}else
			hi = mid;
		free(f.cmd);
	}
	return best;
}

/*
 * The data: a command does not cross the end of a segment, whose last byte is
 * for the end of segment command
 */
static void
put(int v)
{
	if(OutLen == OutCap){
		u8 *p = need(OutCap = OutCap ? OutCap * 2 : 65536);

		if(OutLen)
			memcpy(p, Out, OutLen);
		free(Out);
		Out = p;
	}
	Out[OutLen++] = (u8)v;
}

static int
room(void)
{
	return Opt.seg ? SegStart + Opt.seg - OutLen - 1 : 0x7FFFFFFF;
}

static void
nextsegment(void)
{
	put(0xFC);
	while(OutLen < SegStart + Opt.seg)
		put(0xFF);
	SegStart = OutLen;
	Stats.segments++;
}

static void
putcommand(int type, const u8 *data, int k)
{
	int i;

	switch(type){
	case Copy6: case Fill6: case Skip6:
		put(Types[type].code + k);
		break;
	case Copy8: case Fill8: case Skip8:
		put(Types[type].code);
		put(k);
		break;
	default:
		put(Types[type].code);
		put(k & 0xFF);
		put(k >> 8);
	}
	if(Types[type].run == Identical)
		put(data[0]);
	if(Types[type].data)
		for(i = 0; i < k; i++)
			put(data[i]);
}

/* the fastest copy of k bytes */
static int
bestcopy(int k)
{
	int type = Copy16;

	if(k <= 255 && timeof(Copy8, k) <= timeof(type, k))
		type = Copy8;
	if(k <= 63 && timeof(Copy6, k) <= timeof(type, k))
		type = Copy6;
	return type;
}

static void
write(const struct Command *c, const u8 *cur)
{
	int type = c->type, k = c->count;
	const u8 *data = cur + c->from;

	while(sizeofcmd(type, k) > room()){
		if(Types[type].data){	/* a part of the copy */
			int left = room(), t = left > 255 + 2 ? Copy16 : left > 63 + 1 ? Copy8 : Copy6, n = left - Types[t].head;

			if(n >= k)
				n = k - 1;
			if(n > Types[t].max)
				n = Types[t].max;
			if(n > 0){
				putcommand(t, data, n);
				data += n;
				k -= n;
				type = bestcopy(k);
			}
		}
		nextsegment();
	}
	putcommand(type, data, k);
}

/* what the player does with the bytes from pos; 0: they are wrong */
static int
decode(int pos, u8 *page)
{
	int v = 0;

	while(pos < OutLen){
		int c = Out[pos++], n, kind;

		if(c < 0xC0){
			n = c & 0x3F;
			kind = c >> 6;	/* 0: skip, 1: fill, 2: copy */
		}else if(c >= 0xE0 && c <= 0xE2){
			n = Out[pos++];
			kind = c - 0xE0;
		}else if(c >= 0xE4 && c <= 0xE6){
			n = Out[pos] | Out[pos + 1] << 8;
			pos += 2;
			kind = c - 0xE4;
		}else if(c == 0xFC){
			pos = pos / Opt.seg * Opt.seg + (pos % Opt.seg ? Opt.seg : 0);
			continue;
		}else
			return c == 0xFE || c == 0xF8 || c == 0xF9;
		if(n == 0 || v + n > Size)
			return 0;
		if(kind == 1)
			memset(page + v, Out[pos++], n);
		else if(kind == 2){
			memcpy(page + v, Out + pos, n);
			pos += n;
		}
		v += n;
	}
	return 0;
}

void
mgv_begin(const MgvOptions *o, int size)
{
	int i;

	Opt = *o;
	Size = size;
	Stats.frames = Stats.slow = 0;
	Stats.segments = 1;
	Stats.worst = 0;
	SetVRAM = 126 + (Opt.twopages ? 19 : 0);
	Cost = need((size + 1) * sizeof *Cost);
	Type = need(size + 1);
	Count = need((size + 1) * sizeof *Count);
	Same = need((size + 1) * sizeof *Same);
	Equal = need((size + 1) * sizeof *Equal);
	for(i = 0; i < 9; i++)
		Queue[i] = need((size + 1) * sizeof *Queue[i]);
	for(i = 0; i < 2; i++)
		Page[i] = need(size);
	if(Opt.head == MgvHeadNone)
		return;
	put('M');
	put('G');
	put('V');
	put(1 | (Opt.seg == 16384 ? 0x20 : 0) | (Opt.twopages ? 0x40 : 0) | (Opt.head == MgvHeadFull ? 0x80 : 0));
	if(Opt.head == MgvHeadFull){
		put(Opt.image);
		put(Opt.skip | (Opt.loop ? 0x40 : 0) | (Opt.freq == 60 ? 0x80 : 0));
		put(Opt.width == 512 || Opt.width == 256 ? 0 : Opt.width);
		put(Opt.height);
	}
}

void
mgv_palette(const u8 *colors, int first, int num)
{
	PaletteLen = 0;
	if(first == 0 && num == 16)
		Palette[PaletteLen++] = 0xF8;
	else{
		Palette[PaletteLen++] = 0xF9;
		Palette[PaletteLen++] = (u8)first;
		Palette[PaletteLen++] = (u8)num;
	}
	memcpy(Palette + PaletteLen, colors, num * 2);
	PaletteLen += num * 2;
}

void
mgv_frame(const u8 *data)
{
	int page = Opt.twopages ? NextPage : 0, known = Stats.frames >= (Opt.twopages ? 2 : 1), i, pos = OutLen;
	struct Frame f = search(data, known ? Page[page] : NULL);
	double part;

	NextPage ^= 1;
	for(i = 0; i < f.ncmd; i++)
		write(&f.cmd[i], data);
	if((PaletteLen ? PaletteLen : 1) > room())
		nextsegment();
	if(PaletteLen)
		for(i = 0; i < PaletteLen; i++)
			put(Palette[i]);
	else
		put(0xFE);
	PaletteLen = 0;
	if(!decode(pos, Page[page]) || memcmp(Page[page], data, Size) != 0)
		die("bug: a frame is not decoded as it was");
	Stats.frames++;
	part = f.time * 100 / (budget() * 100 / Opt.load);
	if(part > Stats.worst)
		Stats.worst = part;
	if(f.time > budget())
		Stats.slow++;
	free(f.cmd);
}

u8 *
mgv_end(int *len, MgvStats *stats)
{
	int i;

	if(room() < 1)
		nextsegment();
	put(0xFF);
	free(Cost);
	free(Type);
	free(Count);
	free(Same);
	free(Equal);
	for(i = 0; i < 9; i++)
		free(Queue[i]);
	for(i = 0; i < 2; i++)
		free(Page[i]);
	Stats.bytes = OutLen;
	*stats = Stats;
	*len = OutLen;
	return Out;
}
