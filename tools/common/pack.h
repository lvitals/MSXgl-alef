// The packers of msxzip and msximg, for the unpackers of the engine
//
//   rlep        compress              default value, same byte, same 2 bytes, raw
//   rle0        compress/rle0         runs of zeros and raw data
//   rle4        compress/rle4         runs of 4-bit values
//   rle8        compress/rle8         runs of bytes
//   rleb        compress/rleb         runs of bits, for 1-bit graphics
//   pletter     compress/pletter      Pletter 0.5, by XL2S Entertainment
//   bitbuster   compress/bitbuster    Bitbuster 1.2, by Team Bomba
//   bitbuster2  compress/bitbuster2   Bitbuster 2, by Arjan Bakker
//   lz48        compress/lz48         LZ48, by Roudoudou
//   zx0         compress/zx0          ZX0, by Einar Saukas
#ifndef PACK_H
#define PACK_H

typedef unsigned char u8;

typedef struct
{
	int def_value;	// RLEp: the default value, or -1 to look for the best one
	int no_def;		// RLEp: do not write it (COMPRESS_USE_RLEP_DEFAULT=FALSE)
	int no_zero;	// RLEp: no terminator (COMPRESS_USE_RLEP_FIXSIZE=TRUE)
	int mask;		// RLEp: the type 2 of MSXzip 1.6 (COMPRESS_USE_RLEP_MASK=TRUE)
	int with_size;	// Pletter: the size before the data (PLETTER_LENGTHINDATA=TRUE)
	int quick;		// ZX0: offsets up to 2176 only, faster to pack
} PackOptions;

// The format with a name, or -1
int pack_find(const char *name);
const char *pack_name(int format);
// The unpacker of the engine, without the RAM or VRAM of its end
const char *pack_unpacker(int format);

// Pack data (at least 1 byte), and check that they can be unpacked. Returns
// the packed data (to be freed), or NULL if they are too large for the format
u8 *pack(int format, const PackOptions *options, const u8 *in, int in_len, int *out_len);

#endif
