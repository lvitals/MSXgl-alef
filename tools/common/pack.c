// The packers of msxzip and msximg: see pack.h
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pack.h"

#define INFINITE 0x7FFFFFFF

static const u8 *data;
static u8 *packed;
static int size, packed_size;

// for each position: length of the run, and best chunk to start there
static int *run, *cost, *kind, *length;

static int def_value;
static int with_def, with_zero, with_mask;

static void *alloc(size_t n)
{
	void *p = calloc(n ? n : 1, 1);
	if (!p)
		{
		fprintf(stderr, "out of memory\n");
		exit(1);
	}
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
// RLE0, RLE4, RLE8, RLEb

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

// the runs of 0 and of 1 bits, in turn; an empty run goes on with the same bit
static void pack_rleb(void)
{
	int bit = 0, n = 0;
	for (int i = 0; i < size * 8; i++) {
		if ((data[i / 8] >> (7 - i % 8) & 1) != bit) {
			put(n);
			bit = !bit;
			n = 0;
		} else if (n == 255) {
			put(255);
			put(0);
			n = 0;
		}
		n++;
	}
	put(n);
	put(0);
	put(0);
}

static int unpack_rleb(const u8 *p, u8 *out, int max)
{
	int o = 0;
	for (int bit = 0; p[0] || p[1]; p++, bit = !bit)
		for (int n = *p; n && o < max * 8; n--, o++)
			out[o / 8] |= bit << (7 - o % 8);
	return o / 8;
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
// The LZ formats: a stream of bytes, with bytes of flags among them

static int bit_pos, bit_mask;

static void bits_start(void) { bit_mask = 0; }

static void put_bit(int b)
{
	if (!bit_mask) {
		bit_mask = 128;
		bit_pos = packed_size;
		put(0);
	}
	if (b)
		packed[bit_pos] |= (u8)bit_mask;
	bit_mask >>= 1;
}

// The reader. An access after the end sets in_error
static const u8 *in_data;
static int in_size, in_pos, in_bits, in_mask, in_error;

static void in_start(const u8 *p, int n, int pos)
{
	in_data = p;
	in_size = n;
	in_pos = pos;
	in_mask = in_error = 0;
}

static int get(void)
{
	if (in_pos < in_size)
		return in_data[in_pos++];
	in_error = 1;
	return 0;
}

static int get_bit(void)
{
	int b;
	if (!in_mask) {
		in_mask = 128;
		in_bits = get();
	}
	b = (in_bits & in_mask) != 0;
	in_mask >>= 1;
	return b;
}

// The unpacked data
static u8 *out_data;
static int out_size, out_max;

static void out_start(u8 *p, int max)
{
	out_data = p;
	out_size = 0;
	out_max = max;
}

static void out_byte(int b)
{
	if (out_size < out_max)
		out_data[out_size++] = (u8)b;
	else
		in_error = 1;
}

static void out_copy(int offset, int n)
{
	if (offset > out_size || n > out_max - out_size) {
		in_error = 1;
		return;
	}
	while (n--) {
		out_data[out_size] = out_data[out_size - offset];
		out_size++;
	}
}

static int log2of(int v)
{
	int n = 0;
	while (v >>= 1)
		n++;
	return n;
}

static int gamma_bits(int v) { return 2 * log2of(v) + 1; }

// For each position, the longest match with an offset of at most max, and its
// offset (the nearest one)
static int *link_prev;

static void find_links(void)
{
	static int last[65536];
	memset(last, -1, sizeof last);
	link_prev = alloc((size + 1) * sizeof(int));
	for (int i = 0; i < size; i++) {
		int key = i + 1 < size ? data[i] | data[i + 1] << 8 : -1;
		link_prev[i] = -1;
		if (key >= 0) {
			link_prev[i] = last[key];
			last[key] = i;
		}
	}
}

static void find_matches(int max, int *len, int *off)
{
	for (int i = 0; i < size; i++) {
		len[i] = off[i] = 0;
		for (int p = link_prev[i]; p >= 0 && i - p <= max; p = link_prev[p]) {
			int l = 0;
			if (i + len[i] >= size)
				break;
			if (data[p + len[i]] != data[i + len[i]])
				continue;
			while (i + l < size && data[p + l] == data[i + l]) {
				// skip the runs
				int n = min(run[p + l], run[i + l]);
				l += n;
			}
			if (l > len[i]) {
				len[i] = l;
				off[i] = i - p;
			}
		}
	}
}

// The lengths to try: all up to TRY_ALL, then only the longest
#define TRY_ALL 1024

//-----------------------------------------------------------------------------
// Pletter 0.5: a literal, or a length then an offset of 7 bits or of 8 to 13
// bits (the mode, the same in the whole data)

static const int pletter_max[7] = { 128, 256, 640, 1152, 2176, 4224, 8320 };

// interlaced Elias gamma: 1 and a bit of the value for each one, then 0
static void put_pairs(int v)
{
	for (int b = log2of(v) - 1; b >= 0; b--) {
		put_bit(1);
		put_bit(v >> b & 1);
	}
	put_bit(0);
}

static int parse_lz(const int *slen, const int *llen, int lbits, int maxlen)
{
	cost[size] = 0;
	for (int i = size - 1; i >= 0; i--) {
		cost[i] = 9 + cost[i + 1];
		kind[i] = 0;
		length[i] = 1;
		for (int k = 1; k <= 2; k++) {
			int max = min(k == 1 ? slen[i] : llen[i], maxlen);
			int c = k == 1 ? 9 : lbits;
			for (int n = 2; n <= max; n++) {
				if (n == TRY_ALL)
					n = max;
				try_chunk(i, k, n, c + gamma_bits(n - 1));
			}
		}
	}
	return cost[0];
}

static int pack_pletter(const PackOptions *o)
{
	int *len[7], *off[7], best = 0, best_cost = INFINITE;
	if (size > 0xFFFF)
		return 0;
	find_links();
	for (int q = 0; q < 7; q++) {
		len[q] = alloc(size * sizeof(int));
		off[q] = alloc(size * sizeof(int));
		find_matches(pletter_max[q], len[q], off[q]);
		if (q) {
			int c = parse_lz(len[0], len[q], q == 1 ? 9 : 9 + q, 65535);
			if (c < best_cost) {
				best_cost = c;
				best = q;
			}
		}
	}
	parse_lz(len[0], len[best], best == 1 ? 9 : 9 + best, 65535);
	if (o->with_size) {
		put(size);
		put(size >> 8);
	}
	put_bit((best - 1) >> 2 & 1);
	put_bit((best - 1) >> 1 & 1);
	put_bit((best - 1) & 1);
	put(data[0]);
	for (int i = 1; i < size; i += length[i]) {
		if (!kind[i]) {
			put_bit(0);
			put(data[i]);
			continue;
		}
		put_bit(1);
		put_pairs(length[i] - 1);
		if (kind[i] == 1)
			put(off[0][i] - 1);
		else {
			int v = off[best][i] - 1;
			// an offset that also fits in 7 bits is written as a short one
			if (v < 128)
				put(v);
			else {
				v -= 128;
				put(128 | (v & 127));
				if (best > 1)
					for (int b = best + 6; b >= 7; b--)
						put_bit(v >> b & 1);
			}
		}
	}
	// a length of more than 16 bits
	for (int k = 0; k < 34; k++)
		put_bit(1);
	for (int q = 0; q < 7; q++) {
		free(len[q]);
		free(off[q]);
	}
	free(link_prev);
	return 1;
}

static void unpack_pletter(const PackOptions *o)
{
	int mode;
	if (o->with_size)
		get(), get();
	mode = get_bit() << 2;
	mode |= get_bit() << 1;
	mode |= get_bit();
	out_byte(get());
	while (!in_error) {
		int len = 1, c, b = 0;
		if (!get_bit()) {
			out_byte(get());
			continue;
		}
		while (get_bit()) {
			len = len << 1 | get_bit();
			if (len > 0xFFFF)
				return;
		}
		c = get();
		if (c & 0x80 && mode > 0) {
			for (int k = 1; k < mode; k++)
				b = b << 1 | get_bit();
			b = b << 1 | get_bit();
			if (get_bit()) {
				b++;
				c &= 0x7F;
			}
		}
		out_copy((b << 8 | c) + 1, len + 1);
	}
}

//-----------------------------------------------------------------------------
// Bitbuster 1.2 and 2: a literal, or a match with an offset of 7 or 11 bits.
// The first has the offset then the length, the second the length first

static void put_offset11(int v)
{
	if (v < 128) {
		put(v);
		return;
	}
	put(0x80 | (v & 0x7F));
	for (int b = 10; b >= 7; b--)
		put_bit(v >> b & 1);
}

static int get_offset11(void)
{
	int c = get(), b = 0;
	if (c & 0x80) {
		b = get_bit() << 2;
		b |= get_bit() << 1;
		b |= get_bit();
		if (!get_bit())
			c &= 0x7F;
	}
	return (b << 8 | c) + 1;
}

static void bitbuster_data(int version)
{
	int *len[2], *off[2];
	find_links();
	for (int k = 0; k < 2; k++) {
		len[k] = alloc(size * sizeof(int));
		off[k] = alloc(size * sizeof(int));
		find_matches(k ? 2048 : 128, len[k], off[k]);
	}
	parse_lz(len[0], len[1], 13, 65535);
	for (int i = 0; i < size; i += length[i]) {
		int n = length[i] - 1, v;
		if (!kind[i]) {
			put_bit(0);
			put(data[i]);
			continue;
		}
		v = off[kind[i] - 1][i] - 1;
		put_bit(1);
		if (version == 1) {
			put_offset11(v);
			for (int b = log2of(n); b; b--)
				put_bit(1);
			put_bit(0);
			for (int b = log2of(n) - 1; b >= 0; b--)
				put_bit(n >> b & 1);
		} else {
			put_pairs(n);
			put_offset11(v);
		}
	}
	// the end: a length of 17 bits
	put_bit(1);
	if (version == 1) {
		put(0);
		for (int b = 0; b < 16; b++)
			put_bit(1);
		put_bit(0);
	} else
		for (int b = 0; b < 16; b++) {
			put_bit(1);
			put_bit(0);
		}
	for (int k = 0; k < 2; k++) {
		free(len[k]);
		free(off[k]);
	}
	free(link_prev);
}

static int pack_bitbuster(const PackOptions *o)
{
	(void)o;
	for (int k = 0; k < 4; k++)
		put(size >> 8 * k);
	bitbuster_data(1);
	return 1;
}

static void unpack_bitbuster(const PackOptions *o)
{
	(void)o;
	in_pos = 4;
	while (!in_error) {
		int offset, bits = 0, v = 1;
		if (!get_bit()) {
			out_byte(get());
			continue;
		}
		offset = get_offset11();
		while (get_bit())
			if (++bits > 16)
				in_error = 1;
		if (bits == 16 || in_error)
			return;
		while (bits--)
			v = v << 1 | get_bit();
		out_copy(offset, v + 1);
	}
}

// The data of Bitbuster 2 are blocks with less than 64 KB, packed: all in one,
// or else 32 KB of data in each
static int pack_bitbuster2(const PackOptions *o)
{
	const u8 *all = data;
	int total = size, block = size;
	(void)o;
	for (;;) {
		int num = (total + block - 1) / block;
		if (num > 255)
			return 0;
		packed_size = 0;
		put(num);
		data = all;
		for (int left = total; left; left -= size, data += size) {
			int start = packed_size, n;
			size = min(left, block);
			find_runs();
			packed_size += 2;
			bits_start();
			bitbuster_data(2);
			n = packed_size - start - 2;
			packed[start] = (u8)n;
			packed[start + 1] = (u8)(n >> 8);
			if (n > 0xFFFF)
				break;
			if (left == size) {
				data = all;
				size = total;
				return 1;
			}
		}
		block = 32768;
	}
}

static void unpack_bitbuster2(const PackOptions *o)
{
	int num = get();
	(void)o;
	while (num-- && !in_error) {
		int next = get();
		next |= get() << 8;
		next += in_pos;
		in_mask = 0;
		while (!in_error) {
			int v = 1;
			if (!get_bit()) {
				out_byte(get());
				continue;
			}
			while (v <= 0xFFFF && get_bit())
				v = v << 1 | get_bit();
			if (v > 0xFFFF)
				break;
			out_copy(get_offset11(), v + 1);
		}
		if (in_pos != next)
			in_error = 1;
	}
}

//-----------------------------------------------------------------------------
// LZ48: a literal, then sequences: number of literals and length of the match
// (4 bits each), literals, offset (1 to 255)

static int extra_bytes(int v) { return v >= 15 ? 1 + (v - 15) / 255 : 0; }

static void put_extra(int v)
{
	if (v < 15)
		return;
	for (v -= 15; v >= 255; v -= 255)
		put(255);
	put(v);
}

static int pack_lz48(const PackOptions *o)
{
	int *len = alloc((size + 1) * sizeof(int)), *off = alloc((size + 1) * sizeof(int));
	int *match = alloc((size + 1) * sizeof(int)), *next = alloc((size + 2) * sizeof(int));
	int i;
	(void)o;
	find_links();
	find_matches(255, len, off);
	// cost: from a sequence; match: from the match of a sequence
	cost[size] = 2;
	length[size] = 0;
	match[size] = 1;
	next[size] = next[size + 1] = size;
	for (i = size - 1; i >= 1; i--) {
		match[i] = INFINITE;
		for (int n = 3; n <= len[i]; n++) {
			int c;
			if (n == TRY_ALL)
				n = len[i];
			c = extra_bytes(n - 3) + 1 + cost[i + n];
			if (c < match[i]) {
				match[i] = c;
				kind[i] = n;
			}
		}
		next[i] = match[i] != INFINITE ? i : next[i + 1];
		cost[i] = INFINITE;
		for (int k = next[i];; k = next[k + 1]) {
			int c = 1 + k - i + extra_bytes(k - i);
			if (c >= cost[i])
				break;
			if (c + match[k] < cost[i]) {
				cost[i] = c + match[k];
				length[i] = k - i;
			}
			if (k == size)
				break;
		}
	}
	put(data[0]);
	for (i = 1;;) {
		int n = length[i], k = i + n, l = k < size ? kind[k] - 3 : 0;
		put(min(n, 15) << 4 | min(l, 15));
		put_extra(n);
		put_raw(i, n);
		if (k == size)
			break;
		put_extra(l);
		put(off[k] - 1);
		i = k + l + 3;
	}
	put(255);
	free(len);
	free(off);
	free(match);
	free(next);
	free(link_prev);
	return 1;
}

static int get_extra(int v)
{
	int b;
	if (v == 15)
		do
			v += b = get();
		while (b == 255);
	return v;
}

static void unpack_lz48(const PackOptions *o)
{
	(void)o;
	out_byte(get());
	while (!in_error) {
		int token = get(), n = get_extra(token >> 4), v;
		while (n-- && !in_error)
			out_byte(get());
		n = get_extra(token & 15);
		v = get();
		if (v == 255)
			return;
		out_copy(v + 1, n + 3);
	}
}

//-----------------------------------------------------------------------------
// ZX0 (version 2). The search of the best data is the one of the packer of
// ZX0:
//
//  Copyright (c) 2021, Einar Saukas. All rights reserved.
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//  * Redistributions of source code must retain the above copyright notice,
//    this list of conditions and the following disclaimer.
//  * Redistributions in binary form must reproduce the above copyright notice,
//    this list of conditions and the following disclaimer in the documentation
//    and/or other materials provided with the distribution.
//  * The name of its author may not be used to endorse or promote products
//    derived from this software without specific prior written permission.
//  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
//  AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
//  IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
//  ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
//  LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
//  CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
//  SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
//  INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
//  CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
//  ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
//  POSSIBILITY OF SUCH DAMAGE.

// A block of the data: the last byte of it, its offset (0: literals) and the
// size in bits of the data up to there. The ones that are not used by another
// (refs) are used again
typedef struct Block
{
	struct Block *chain, *ghost;
	int bits, index, offset, refs;
} Block;

typedef struct Pool
{
	struct Pool *next;
	int used;
	Block blocks[10000];
} Pool;

static Pool *pool;
static Block *ghosts;

static Block *new_block(int bits, int index, int offset, Block *chain)
{
	Block *b = ghosts;
	if (b) {
		ghosts = b->ghost;
		if (b->chain && !--b->chain->refs) {
			b->chain->ghost = ghosts;
			ghosts = b->chain;
		}
	} else {
		if (!pool || pool->used == 10000) {
			Pool *p = alloc(sizeof(Pool));
			p->next = pool;
			pool = p;
		}
		b = &pool->blocks[pool->used++];
	}
	b->bits = bits;
	b->index = index;
	b->offset = offset;
	b->refs = 0;
	b->chain = chain;
	if (chain)
		chain->refs++;
	return b;
}

static void drop_block(Block *b)
{
	if (!--b->refs) {
		b->ghost = ghosts;
		ghosts = b;
	}
}

static void set_block(Block **p, Block *b)
{
	b->refs++;
	if (*p)
		drop_block(*p);
	*p = b;
}

static int zx0_backtrack;

static void zx0_bit(int b)
{
	if (zx0_backtrack) {
		if (b)
			packed[packed_size - 1] |= 1;
		zx0_backtrack = 0;
	} else
		put_bit(b);
}

static void zx0_gamma(int v, int invert)
{
	for (int b = log2of(v) - 1; b >= 0; b--) {
		zx0_bit(0);
		zx0_bit((v >> b & 1) ^ invert);
	}
	zx0_bit(1);
}

// The matches to end literals with: only the ones that can still give the best
// literals, so a few
static Block *ends[64];
static int end_num;

// (from one to the next the cost grows, and the size of the length is at most
// 40 bits: 64 are enough)
static int end_cost(const Block *b) { return b->bits - 8 * b->index; }

static void add_end(Block *b)
{
	// a match that ends later is better than the ones before with the same cost
	while (end_num && end_cost(ends[end_num - 1]) >= end_cost(b))
		drop_block(ends[--end_num]);
	if (end_num == 64) {
		drop_block(ends[0]);
		memmove(ends, ends + 1, 63 * sizeof ends[0]);
		end_num--;
	}
	b->refs++;
	ends[end_num++] = b;
}

// The bytes inside of a run that repeats 1, 2 or 4 bytes: between two of them,
// only the match with the bytes just before is looked for (a plain background
// has a match at all its bytes with all the offsets, and none is better)
#define RUN_FIRST 16
#define RUN_LAST 8

static int pack_zx0(const PackOptions *o)
{
	int limit = o->quick ? 2176 : 32640, last = 1, pos = 0;
	int max = size < limit ? size : limit, *mlen, *mend, *blen, *prev_same, *prev_edge, *period, last_same[256], last_edge[256];
	Block **literal, **match, **best, *b, *list = NULL;
	literal = alloc((max + 1) * sizeof(Block *));
	match = alloc((max + 1) * sizeof(Block *));
	best = alloc(size * sizeof(Block *));
	mlen = alloc((max + 1) * sizeof(int));	// the match with each offset
	mend = alloc((max + 1) * sizeof(int));	// and its last byte
	blen = alloc((size + 3) * sizeof(int));
	prev_same = alloc(size * sizeof(int));
	memset(last_same, -1, sizeof last_same);
	// the byte before with the same value; the same out of the runs
	prev_edge = alloc(size * sizeof(int));
	period = alloc(size * sizeof(int));
	memset(period, 0, size * sizeof(int));
	memset(last_edge, -1, sizeof last_edge);
	for (int n = 4; n; n /= 2)
		for (int i = n, start = n; i <= size; i++)
			if (i == size || data[i] != data[i - n]) {
				for (int k = start + RUN_FIRST; k < i - RUN_LAST; k++)
					period[k] = n;
				start = i + 1;
			}
	for (int i = 0; i < size; i++) {
		prev_same[i] = last_same[data[i]];
		last_same[data[i]] = i;
		prev_edge[i] = last_edge[data[i]];
		if (!period[i])
			last_edge[data[i]] = i;
	}
	blen[2] = 2;
	pool = NULL;
	ghosts = NULL;
	end_num = 0;
	set_block(&match[1], new_block(-1, -1, 1, NULL));
	add_end(match[1]);
	for (int i = 0; i < size; i++) {
		int bsize = 2;
		Block *from = NULL, *end = NULL;
		int from_bits = INFINITE;
		// literals
		for (int k = end_num - 1; k >= 0; k--) {
			int n = i - ends[k]->index, bits = ends[k]->bits + 1 + gamma_bits(n) + n * 8;
			if (bits < from_bits) {
				from_bits = bits;
				from = ends[k];
			}
		}
		set_block(&best[i], new_block(from_bits, i, 0, from));
		int *prev = period[i] ? prev_edge : prev_same, p = prev[i], next;
		if (period[i] && period[i - period[i]])
			p = i - period[i];
		for (; p >= 0 && i - p <= limit; p = next) {
			int off = i - p, n, bits;
			next = prev[p];
			if (period[i] && period[p])
				next = prev[i];
			// the match may come from before the bytes that were not looked at
			if (mlen[off] && mend[off] < i && !memcmp(data + mend[off], data + mend[off] - off, i - mend[off])) {
				mlen[off] += i - mend[off];
				mend[off] = i;
			}
			if (mend[off] != i || !mlen[off]) {
				// the first byte of a match, after literals
				mlen[off] = 0;
				if (match[off]) {
					n = i - 1 - match[off]->index;
					if (n > 0)
						set_block(&literal[off], new_block(match[off]->bits + 1 + gamma_bits(n) + n * 8,
							i - 1, 0, match[off]));
				}
			}
			mend[off] = i + 1;
			// a match with the last offset
			if (literal[off]) {
				n = i - literal[off]->index;
				bits = literal[off]->bits + 1 + gamma_bits(n);
				set_block(&match[off], new_block(bits, i, off, literal[off]));
				if (best[i]->bits > bits)
					set_block(&best[i], match[off]);
			}
			// a match with a new offset
			if (++mlen[off] > 1) {
				if (bsize < mlen[off]) {
					bits = best[i - blen[bsize]]->bits + gamma_bits(blen[bsize] - 1);
					do {
						int bits2;
						bsize++;
						bits2 = best[i - bsize]->bits + gamma_bits(bsize - 1);
						if (bits2 <= bits) {
							blen[bsize] = bsize;
							bits = bits2;
						} else
							blen[bsize] = blen[bsize - 1];
					} while (bsize < mlen[off]);
				}
				n = blen[mlen[off]];
				bits = best[i - n]->bits + 8 + gamma_bits((off - 1) / 128 + 1) + gamma_bits(n - 1);
				if (!match[off] || match[off]->index != i || match[off]->bits > bits) {
					set_block(&match[off], new_block(bits, i, off, best[i - n]));
					if (best[i]->bits > bits)
						set_block(&best[i], match[off]);
				}
			}
			if (match[off] && match[off]->index == i && (!end || match[off]->bits < end->bits))
				end = match[off];
		}
		if (end)
			add_end(end);
	}
	// the blocks from the first one
	for (b = best[size - 1]; b;) {
		Block *prev = b->chain;
		b->chain = list;
		list = b;
		b = prev;
	}
	zx0_backtrack = 1;
	put(0);		// there is no first flag: the bit written here is dropped
	packed_size = 0;
	for (b = list; b->chain; b = b->chain) {
		Block *c = b->chain;
		int n = c->index - b->index;
		if (b == list)
			zx0_backtrack = 0;	// the first block is always of literals
		else
			zx0_bit(c->offset && c->offset != last);
		if (!c->offset) {
			zx0_gamma(n, 0);
			put_raw(pos, n);
		} else if (c->offset == last)
			zx0_gamma(n, 0);
		else {
			last = c->offset;
			zx0_gamma((last - 1) / 128 + 1, 1);
			put((127 - (last - 1) % 128) << 1);
			zx0_backtrack = 1;
			zx0_gamma(n - 1, 0);
		}
		pos += n;
	}
	zx0_bit(1);
	zx0_gamma(256, 1);
	while (pool) {
		Pool *p = pool->next;
		free(pool);
		pool = p;
	}
	free(literal);
	free(match);
	free(best);
	free(mlen);
	free(mend);
	free(blen);
	free(prev_same);
	free(prev_edge);
	free(period);
	return 1;
}

static int zx0_get_gamma(int first, int invert)
{
	int v = 1, b = first >= 0 ? first : get_bit();
	while (!b && !in_error) {
		v = v << 1 | (get_bit() ^ invert);
		if (v > 0xFFFF)
			in_error = 1;
		b = get_bit();
	}
	return v;
}

static void unpack_zx0(const PackOptions *o)
{
	int last = 1;
	(void)o;
	while (!in_error) {
		int n = zx0_get_gamma(-1, 0);
		while (n-- && !in_error)
			out_byte(get());
		if (!get_bit()) {
			out_copy(last, zx0_get_gamma(-1, 0));
			if (!get_bit())
				continue;
		}
		do {
			int high = zx0_get_gamma(-1, 1), low;
			if (high == 256)
				return;
			low = get();
			last = high * 128 - (low >> 1);
			out_copy(last, zx0_get_gamma(low & 1, 0) + 1);
		} while (!in_error && get_bit());
	}
}

//-----------------------------------------------------------------------------
// The RLE formats, with the same interface

static int pack_rle(void (*pack)(void))
{
	pack();
	return 1;
}

static int do_rle0(const PackOptions *o) { (void)o; return pack_rle(pack_rle0); }
static int do_rle4(const PackOptions *o) { (void)o; return pack_rle(pack_rle4); }
static int do_rle8(const PackOptions *o) { (void)o; return pack_rle(pack_rle8); }
static int do_rleb(const PackOptions *o) { (void)o; return pack_rle(pack_rleb); }
static int do_rlep(const PackOptions *o)
{
	def_value = o->def_value;
	with_def = !o->no_def;
	with_zero = !o->no_zero;
	with_mask = o->mask;
	return pack_rle(pack_rlep);
}

static void un_rle0(const PackOptions *o) { (void)o; out_size = unpack_rle0(in_data, out_data); }
static void un_rle4(const PackOptions *o) { (void)o; out_size = unpack_rle4(in_data, out_data); }
static void un_rle8(const PackOptions *o) { (void)o; out_size = unpack_rle8(in_data, out_data); }
static void un_rleb(const PackOptions *o) { (void)o; out_size = unpack_rleb(in_data, out_data, size); }
static void un_rlep(const PackOptions *o) { (void)o; out_size = unpack_rlep(in_data, out_data); }

static const struct {
	const char *name, *unpacker;
	int (*pack)(const PackOptions *);
	void (*unpack)(const PackOptions *);
} formats[] = {
	{ "rlep", "RLEp_UnpackTo", do_rlep, un_rlep },
	{ "rle0", "RLE0_UnpackTo", do_rle0, un_rle0 },
	{ "rle4", "RLE4_UnpackTo", do_rle4, un_rle4 },
	{ "rle8", "RLE8_UnpackTo", do_rle8, un_rle8 },
	{ "rleb", "RLEb_UnpackTo", do_rleb, un_rleb },
	{ "pletter", "Pletter_UnpackTo", pack_pletter, unpack_pletter },
	{ "bitbuster", "Bitbuster_UnpackTo", pack_bitbuster, unpack_bitbuster },
	{ "bitbuster2", "Bitbuster2_UnpackTo", pack_bitbuster2, unpack_bitbuster2 },
	{ "lz48", "LZ48_UnpackTo", pack_lz48, unpack_lz48 },
	{ "zx0", "ZX0_UnpackTo", pack_zx0, unpack_zx0 },
};

#define FORMAT_NUM ((int)(sizeof formats / sizeof formats[0]))

int pack_find(const char *name)
{
	for (int f = 0; f < FORMAT_NUM; f++)
		if (!strcmp(name, formats[f].name))
			return f;
	return -1;
}

const char *pack_name(int format) { return formats[format].name; }
const char *pack_unpacker(int format) { return formats[format].unpacker; }

u8 *pack(int format, const PackOptions *o, const u8 *in, int in_len, int *out_len)
{
	u8 *check;
	int ok;

	data = in;
	size = in_len;
	packed_size = 0;
	// the worst cases: RLEb, then RLE4 and RLE8
	packed = alloc((size_t)size * (formats[format].pack == do_rleb ? 8 : 2) + 1024);
	check = alloc((size_t)size + 256);
	run = alloc((size + 1) * sizeof(int));
	cost = alloc((size + 1) * sizeof(int));
	kind = alloc((size + 1) * sizeof(int));
	length = alloc((size + 1) * sizeof(int));
	find_runs();
	bits_start();
	ok = formats[format].pack(o);
	if (ok) {
		in_start(packed, packed_size, 0);
		out_start(check, size);
		formats[format].unpack(o);
		if (in_error || out_size != size || memcmp(data, check, size)) {
			fprintf(stderr, "internal error: the %s data are wrong\n", formats[format].name);
			exit(1);
		}
	}
	free(check);
	free(run);
	free(cost);
	free(kind);
	free(length);
	if (!ok) {
		free(packed);
		return NULL;
	}
	*out_len = packed_size;
	return packed;
}
