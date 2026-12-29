/* msxtool: the file work of the MSXgl builds, so that they need only make,
 * alefc and the shell
 *
 *   msxtool mkdir dir...              make each directory and its parents
 *   msxtool rm path...                remove files and directory trees
 *   msxtool cp [-m mode] [-x ext] src... dest
 *                                     copy files and directory trees (with
 *                                     -x, only the files ending in ext);
 *                                     dest is a directory when there are
 *                                     several sources or it is one
 *   msxtool ar archive member...      a new archive (GNU ar format) of the
 *                                     members
 *   msxtool newer file path...        exit 0 when file is missing or a file
 *                                     under one of the paths is newer
 *   msxtool size file                 the size of a file, in bytes
 *   msxtool rawid file                the name of a raw file as a C name:
 *                                     its last component in capitals, its
 *                                     first '.' as '_'
 */
#define _POSIX_C_SOURCE 200809L
#include <dirent.h>
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

enum { MaxPath = 4096 };

static const char *cmd;

static void
fail(const char *what, const char *path)
{
	fprintf(stderr, "msxtool %s: %s: %s\n", cmd, path, what ? what : strerror(errno));
	exit(1);
}

static void
join(char *out, const char *dir, const char *name)
{
	if(strlen(dir) + 1 + strlen(name) >= MaxPath)
		fail("path too long", name);
	sprintf(out, "%s/%s", dir, name);
}

static const char *
base(const char *path)
{
	const char *s = strrchr(path, '/');

	return s ? s + 1 : path;
}

static int
isdir(const char *path)
{
	struct stat st;

	return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

/*
 * mkdir
 */
static void
mkdirs(const char *path)
{
	char p[MaxPath], *s;

	if(strlen(path) >= MaxPath)
		fail("path too long", path);
	strcpy(p, path);
	for(s = p + 1; ; s++){
		if(*s == '/' || *s == 0){
			char c = *s;

			*s = 0;
			if(mkdir(p, 0755) != 0 && errno != EEXIST)
				fail(NULL, p);
			if(c == 0)
				break;
			*s = c;
		}
	}
	if(!isdir(path))
		fail("not a directory", path);
}

/*
 * rm
 */
static void
rmtree(const char *path)
{
	struct stat st;

	if(lstat(path, &st) != 0){
		if(errno == ENOENT)
			return;
		fail(NULL, path);
	}
	if(S_ISDIR(st.st_mode)){
		DIR *d = opendir(path);
		struct dirent *e;
		char sub[MaxPath];

		if(d == NULL)
			fail(NULL, path);
		while((e = readdir(d)) != NULL){
			if(strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0)
				continue;
			join(sub, path, e->d_name);
			rmtree(sub);
		}
		closedir(d);
		if(rmdir(path) != 0)
			fail(NULL, path);
	}else if(unlink(path) != 0)
		fail(NULL, path);
}

/*
 * cp
 */
static int mode = -1;
static const char *ext;

static int
hasext(const char *name)
{
	size_t n = strlen(name), m;

	if(ext == NULL)
		return 1;
	m = strlen(ext);
	return n >= m && strcmp(name + n - m, ext) == 0;
}

static void
copyfile(const char *src, const char *dst)
{
	FILE *in = fopen(src, "rb"), *out;
	char buf[65536];
	size_t n;
	struct stat st;

	if(in == NULL)
		fail(NULL, src);
	if(stat(src, &st) != 0)
		fail(NULL, src);
	if((out = fopen(dst, "wb")) == NULL)
		fail(NULL, dst);
	while((n = fread(buf, 1, sizeof buf, in)) > 0)
		if(fwrite(buf, 1, n, out) != n)
			fail(NULL, dst);
	if(ferror(in))
		fail(NULL, src);
	fclose(in);
	if(fclose(out) != 0)
		fail(NULL, dst);
	if(chmod(dst, mode >= 0 ? (mode_t)mode : (st.st_mode & 0777)) != 0)
		fail(NULL, dst);
}

/* src into dst (a tree into a tree): with -x, only the files of ext and the
 * directories that hold some */
static int
copytree(const char *src, const char *dst)
{
	DIR *d;
	struct dirent *e;
	char s[MaxPath], t[MaxPath];
	int any = 0;

	if(!isdir(src)){
		if(!hasext(src))
			return 0;
		copyfile(src, dst);
		return 1;
	}
	if((d = opendir(src)) == NULL)
		fail(NULL, src);
	while((e = readdir(d)) != NULL){
		if(strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0)
			continue;
		join(s, src, e->d_name);
		join(t, dst, e->d_name);
		if(isdir(s)){
			mkdirs(t);
			if(copytree(s, t))
				any = 1;
			else if(ext)
				rmdir(t);
		}else if(hasext(e->d_name)){
			copyfile(s, t);
			any = 1;
		}
	}
	closedir(d);
	return any;
}

static void
cp(int argc, char **argv)
{
	const char *dest;
	char t[MaxPath];
	int i, todir;

	while(argc > 1 && argv[0][0] == '-'){
		if(strcmp(argv[0], "-m") == 0){
			mode = (int)strtol(argv[1], NULL, 8);
			argv += 2;
			argc -= 2;
		}else if(strcmp(argv[0], "-x") == 0){
			ext = argv[1];
			argv += 2;
			argc -= 2;
		}else
			fail("unknown option", argv[0]);
	}
	if(argc < 2)
		fail("usage: msxtool cp [-m mode] [-x ext] src... dest", "cp");
	dest = argv[argc - 1];
	todir = argc > 2 || isdir(dest);
	for(i = 0; i < argc - 1; i++){
		if(todir)
			join(t, dest, base(argv[i]));
		else
			strcpy(t, dest);
		if(isdir(argv[i])){
			mkdirs(t);
			if(!copytree(argv[i], t) && ext)
				rmdir(t);
		}else
			copytree(argv[i], t);
	}
}

/*
 * ar
 */
static void
arheader(FILE *f, const char *name, long size)
{
	char h[61];

	sprintf(h, "%-16s%-12d%-6d%-6d%-8o%-10ld`\n", name, 0, 0, 0, 0644, size);
	fwrite(h, 1, 60, f);
}

static void
ar(int argc, char **argv)
{
	FILE *f;
	char *longnames = NULL;
	long nlong = 0;
	int i;

	if(argc < 1)
		fail("usage: msxtool ar archive member...", "ar");
	/* the names over 15 characters, in the "//" member */
	for(i = 1; i < argc; i++){
		const char *n = base(argv[i]);

		if(strlen(n) > 15){
			char *p = realloc(longnames, (size_t)nlong + strlen(n) + 3);

			if(p == NULL)
				fail("out of memory", n);
			longnames = p;
			nlong += sprintf(longnames + nlong, "%s/\n", n);
		}
	}
	if((f = fopen(argv[0], "wb")) == NULL)
		fail(NULL, argv[0]);
	fwrite("!<arch>\n", 1, 8, f);
	if(nlong){
		arheader(f, "//", nlong);
		fwrite(longnames, 1, (size_t)nlong, f);
		if(nlong & 1)
			fputc('\n', f);
	}
	for(i = 1, nlong = 0; i < argc; i++){
		const char *n = base(argv[i]);
		FILE *in = fopen(argv[i], "rb");
		char name[32], buf[65536];
		long size;
		size_t k;

		if(in == NULL)
			fail(NULL, argv[i]);
		fseek(in, 0, SEEK_END);
		size = ftell(in);
		fseek(in, 0, SEEK_SET);
		if(strlen(n) > 15){
			sprintf(name, "/%ld", nlong);
			nlong += (long)strlen(n) + 2;
		}else
			sprintf(name, "%s/", n);
		arheader(f, name, size);
		while((k = fread(buf, 1, sizeof buf, in)) > 0)
			fwrite(buf, 1, k, f);
		fclose(in);
		if(size & 1)
			fputc('\n', f);
	}
	if(fclose(f) != 0)
		fail(NULL, argv[0]);
	free(longnames);
}

/*
 * newer
 */
static int
anynewer(const char *path, const struct stat *ref)
{
	struct stat st;
	DIR *d;
	struct dirent *e;
	char sub[MaxPath];
	int r = 0;

	if(stat(path, &st) != 0)
		return 0;
	if(!S_ISDIR(st.st_mode))
		return st.st_mtime > ref->st_mtime;
	if((d = opendir(path)) == NULL)
		fail(NULL, path);
	while(!r && (e = readdir(d)) != NULL){
		if(strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0)
			continue;
		join(sub, path, e->d_name);
		r = anynewer(sub, ref);
	}
	closedir(d);
	return r;
}

int
main(int argc, char **argv)
{
	int i;

	if(argc < 2){
		fprintf(stderr, "usage: msxtool mkdir|rm|cp|ar|newer|size|rawid ...\n");
		return 2;
	}
	cmd = argv[1];
	if(strcmp(cmd, "mkdir") == 0){
		for(i = 2; i < argc; i++)
			mkdirs(argv[i]);
	}else if(strcmp(cmd, "rm") == 0){
		for(i = 2; i < argc; i++)
			rmtree(argv[i]);
	}else if(strcmp(cmd, "cp") == 0)
		cp(argc - 2, argv + 2);
	else if(strcmp(cmd, "ar") == 0)
		ar(argc - 2, argv + 2);
	else if(strcmp(cmd, "newer") == 0){
		struct stat ref;

		if(argc < 3)
			fail("usage: msxtool newer file path...", "newer");
		if(stat(argv[2], &ref) != 0)
			return 0;
		for(i = 3; i < argc; i++)
			if(anynewer(argv[i], &ref))
				return 0;
		return 1;
	}else if(strcmp(cmd, "size") == 0){
		struct stat st;

		if(argc != 3)
			fail("usage: msxtool size file", "size");
		if(stat(argv[2], &st) != 0)
			fail(NULL, argv[2]);
		printf("%ld\n", (long)st.st_size);
	}else if(strcmp(cmd, "rawid") == 0){
		const char *s;
		int dot = 0;

		if(argc != 3)
			fail("usage: msxtool rawid file", "rawid");
		for(s = base(argv[2]); *s; s++){
			if(*s == '.' && !dot){
				putchar('_');
				dot = 1;
			}else
				putchar(toupper((unsigned char)*s));
		}
		putchar('\n');
	}else{
		fprintf(stderr, "msxtool: unknown command %s\n", cmd);
		return 2;
	}
	return 0;
}
