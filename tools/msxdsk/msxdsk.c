/* msxdsk: an MSX disk image (FAT12, 9 sectors per track; 720 KB double
 * sided or 360 KB single sided) holding the given files in its root
 * directory.
 *
 *   msxdsk -o out.dsk [-size 720|360] [-boot file] [-n NAME] file...
 *
 * -n NAME: the next file is stored as NAME.
 *
 * -boot: the boot sector, from a file of 512 bytes or less (a boot sector
 * built from bootsector.asm) or from the first sector of a disk image (the
 * boot sector of an MSX-DOS disk). Without it the disk has no boot code.
 * Each file is stored under its name in 8.3 form, in upper case. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
	SecSize = 512,
	SecPerClus = 2,
	ResSectors = 1,
	Fats = 2,
	RootEntries = 112,
	RootSectors = RootEntries * 32 / SecSize,
	MaxSectors = 1440,
};

/* the geometry: 720 KB (default) or 360 KB */
static int Sectors = 1440, FatSectors = 3, Sides = 2, Media = 0xF9;
#define DataSector	(ResSectors + Fats * FatSectors + RootSectors)
#define Clusters	((Sectors - DataSector) / SecPerClus)

static unsigned char disk[MaxSectors * SecSize];

static void
die(const char *fmt, const char *arg)
{
	fprintf(stderr, "msxdsk: ");
	fprintf(stderr, fmt, arg);
	fprintf(stderr, "\n");
	exit(1);
}

static unsigned char *
readfile(const char *path, long *len)
{
	FILE *f;
	unsigned char *buf;
	long n;

	f = fopen(path, "rb");
	if(f == NULL)
		die("cannot open '%s'", path);
	if(fseek(f, 0, SEEK_END) != 0 || (n = ftell(f)) < 0 || fseek(f, 0, SEEK_SET) != 0)
		die("cannot read '%s'", path);
	buf = malloc(n ? (size_t)n : 1);
	if(buf == NULL)
		die("out of memory for '%s'", path);
	if(n && fread(buf, 1, (size_t)n, f) != (size_t)n)
		die("cannot read '%s'", path);
	fclose(f);
	*len = n;
	return buf;
}

static void
put16(unsigned char *p, unsigned v)
{
	p[0] = v & 0xFF;
	p[1] = (v >> 8) & 0xFF;
}

/* The BIOS parameter block of this geometry, in the boot sector */
static void
setbpb(unsigned char *b)
{
	put16(b + 0x0B, SecSize);
	b[0x0D] = SecPerClus;
	put16(b + 0x0E, ResSectors);
	b[0x10] = Fats;
	put16(b + 0x11, RootEntries);
	put16(b + 0x13, Sectors);
	b[0x15] = Media;
	put16(b + 0x16, FatSectors);
	put16(b + 0x18, 9);		/* sectors per track */
	put16(b + 0x1A, Sides);
	put16(b + 0x1C, 0);		/* hidden sectors */
}

static void
setfat(unsigned cluster, unsigned value)
{
	int f;

	for(f = 0; f < Fats; f++) {
		unsigned char *fat = disk + (ResSectors + f * FatSectors) * SecSize;
		unsigned char *p = fat + cluster * 3 / 2;

		if(cluster & 1) {
			p[0] = (unsigned char)((p[0] & 0x0F) | ((value << 4) & 0xF0));
			p[1] = (unsigned char)(value >> 4);
		}else{
			p[0] = (unsigned char)value;
			p[1] = (unsigned char)((p[1] & 0xF0) | ((value >> 8) & 0x0F));
		}
	}
}

/* "dir/name.ext" -> "NAME    EXT" */
static void
dosname(const char *path, char out[11])
{
	const char *base = strrchr(path, '/');
	int i, j;

	base = base ? base + 1 : path;
	memset(out, ' ', 11);
	for(i = 0, j = 0; base[j] && base[j] != '.' && i < 8; j++)
		out[i++] = (char)toupper((unsigned char)base[j]);
	while(base[j] && base[j] != '.')
		j++;
	if(base[j] == '.')
		for(j++, i = 8; base[j] && i < 11; j++)
			out[i++] = (char)toupper((unsigned char)base[j]);
}

int
main(int argc, char **argv)
{
	const char *out = NULL, *boot = NULL;
	unsigned next = 2;		/* first data cluster */
	int i, nfiles = 0;
	FILE *f;

	for(i = 1; i < argc && argv[i][0] == '-' && strcmp(argv[i], "-n"); i++) {
		if(!strcmp(argv[i], "-o") && i + 1 < argc)
			out = argv[++i];
		else if(!strcmp(argv[i], "-boot") && i + 1 < argc)
			boot = argv[++i];
		else if(!strcmp(argv[i], "-size") && i + 1 < argc) {
			i++;
			if(!strcmp(argv[i], "360") || !strcmp(argv[i], "360K")) {
				Sectors = 720;
				FatSectors = 2;
				Sides = 1;
				Media = 0xF8;
			}else if(strcmp(argv[i], "720") && strcmp(argv[i], "720K"))
				die("-size '%s': 720 or 360", argv[i]);
		}
		else
			die("unknown option '%s' (usage: msxdsk -o out.dsk [-size 720|360] [-boot file] file...)", argv[i]);
	}
	if(out == NULL)
		die("%s", "no output (usage: msxdsk -o out.dsk [-size 720|360] [-boot file] file...)");

	/* boot sector: the given one (up to 512 bytes, or the first sector of
	 * a disk image), with the parameters of this geometry */
	if(boot != NULL) {
		long n;
		unsigned char *b = readfile(boot, &n);

		memcpy(disk, b, (size_t)(n < SecSize ? n : SecSize));
		free(b);
	}else{
		disk[0] = 0xEB;
		disk[1] = 0xFE;
		disk[2] = 0x90;
		memcpy(disk + 3, "MSXDSK  ", 8);
		disk[0x1E] = 0xC9;		/* boot code: ret */
	}
	setbpb(disk);

	/* FAT: the media byte, then the clusters of each file */
	setfat(0, 0xF00 | Media);
	setfat(1, 0xFFF);

	for(; i < argc; i++) {
		const char *name = NULL;
		long n, done;
		unsigned char *data, *ent;
		unsigned first, c;

		/* -n NAME file: the file under another name */
		if(!strcmp(argv[i], "-n") && i + 2 < argc) {
			name = argv[i + 1];
			i += 2;
		}
		data = readfile(argv[i], &n);
		first = n ? next : 0;

		if(nfiles >= RootEntries)
			die("too many files ('%s')", argv[i]);
		ent = disk + (ResSectors + Fats * FatSectors) * SecSize + nfiles++ * 32;
		dosname(name ? name : argv[i], (char *)ent);
		ent[11] = 0x20;			/* archive */
		put16(ent + 26, first);
		put16(ent + 28, (unsigned)(n & 0xFFFF));
		put16(ent + 30, (unsigned)(n >> 16));
		for(done = 0; done < n; done += SecPerClus * SecSize) {
			long k = n - done < SecPerClus * SecSize ? n - done : SecPerClus * SecSize;

			c = next++;
			if(c >= (unsigned)(Clusters + 2))
				die("disk full ('%s')", argv[i]);
			memcpy(disk + (DataSector + (c - 2) * SecPerClus) * SecSize, data + done, (size_t)k);
			setfat(c, done + SecPerClus * SecSize >= n ? 0xFFF : c + 1);
		}
		free(data);
	}

	f = fopen(out, "wb");
	if(f == NULL || fwrite(disk, 1, (size_t)Sectors * SecSize, f) != (size_t)Sectors * SecSize || fclose(f) != 0)
		die("cannot write '%s'", out);
	return 0;
}
