/* msxloc: the localization data of an MSXgl program, from .ini files
 *
 *   msxloc -o out.h [-s g_LocData] [-split] file.ini...
 *
 * Each [lang] section holds key = "text" entries (a key given twice in a
 * section is one text, joined with \n) and @key = "value" settings
 * (@Offset: added to each MSX code; @Charset: the characters of a custom
 * font, in order). Lines starting with ; or # are comments. The text is
 * UTF-8, converted to the MSX character set of its language (international,
 * Japanese, Korean, Russian, Arabic); a character with no MSX code becomes
 * 0x1C. The output is a C header: LANG_<lang> and TEXT_<key> numbers, and
 * the table of the texts, [LANG_MAX][TEXT_MAX] (with -split, the numbers in
 * out_def.h).
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

struct CharMap
{
	unsigned long code;
	int n;
	unsigned char msx[2];
};

#include "charmap.h"

enum { MaxUnits = 4096, MaxLangs = 64, MaxTexts = 512, InvalidChar = 0x1C };

/* a string of UTF-16 units, as the text is handled */
struct Units
{
	int n;
	unsigned short u[MaxUnits];
};

struct Lang
{
	char name[32];
	char *text[MaxTexts];	/* by text index; NULL: none */
};

static struct Lang langs[MaxLangs];
static int nlangs;
static char *texts[MaxTexts];
static int ntexts;

/* the settings of the current section */
static int charOffset;
static struct Units charSet;

static void
fail(const char *msg, const char *arg)
{
	fprintf(stderr, "msxloc: %s%s\n", msg, arg ? arg : "");
	exit(1);
}

static void *
xmalloc(size_t n)
{
	void *p = malloc(n);

	if(p == NULL)
		fail("out of memory", NULL);
	return p;
}

static char *
xstrdup(const char *s)
{
	return strcpy(xmalloc(strlen(s) + 1), s);
}

static void
unit(struct Units *s, unsigned long u)
{
	if(s->n >= MaxUnits)
		fail("text too long", NULL);
	s->u[s->n++] = (unsigned short)u;
}

/* UTF-8 (n bytes) to UTF-16 units */
static void
utf16(struct Units *s, const unsigned char *p, size_t n)
{
	size_t i = 0;

	s->n = 0;
	while(i < n){
		unsigned long c = p[i];
		int more = 0;

		if(c >= 0xF0 && c < 0xF8){
			c &= 0x07;
			more = 3;
		}else if(c >= 0xE0){
			c &= 0x0F;
			more = 2;
		}else if(c >= 0xC0){
			c &= 0x1F;
			more = 1;
		}
		i++;
		while(more-- > 0 && i < n && (p[i] & 0xC0) == 0x80)
			c = (c << 6) | (p[i++] & 0x3F);
		if(c > 0xFFFF){
			c -= 0x10000;
			unit(s, 0xD800 + (c >> 10));
			unit(s, 0xDC00 + (c & 0x3FF));
		}else
			unit(s, c);
	}
}

static const struct CharMap *
lookup(const struct CharMap *map, size_t n, unsigned long code)
{
	size_t lo = 0, hi = n;

	while(lo < hi){
		size_t mid = (lo + hi) / 2;

		if(map[mid].code == code)
			return &map[mid];
		if(map[mid].code < code)
			lo = mid + 1;
		else
			hi = mid;
	}
	return NULL;
}

/* the output text */
static char out[MaxUnits * 8];
static size_t outn;

static void
put(const char *s)
{
	size_t n = strlen(s);

	if(outn + n >= sizeof out)
		fail("text too long", NULL);
	memcpy(out + outn, s, n + 1);
	outn += n;
}

static void
puthex(unsigned long code)
{
	char b[16];

	sprintf(b, "\\x%02lX", code);
	put(b);
}

static int
ishexcode(unsigned long c)
{
	return (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F') || (c >= '0' && c <= '9');
}

/* the units of s in the MSX character set of map: printable ASCII as
 * itself, anything else as \xNN (an ASCII hex digit after \xNN too, which
 * C would take as part of it) */
static void
mapchars(const struct Units *s, const struct CharMap *map, size_t mapn)
{
	int i, j, prevHex = 0;

	outn = 0;
	out[0] = 0;
	for(i = 0; i < s->n; i++){
		unsigned long code = s->u[i];

		if(charSet.n){
			if(code == '\\' && i + 1 < s->n && s->u[i + 1] == 'n'){
				put("\\n");
				i++;
			}else{
				for(j = 0; j < charSet.n && charSet.u[j] != code; j++)
					;
				puthex(j == charSet.n ? code : (unsigned long)(j + charOffset));
			}
		}else{
			const struct CharMap *m = lookup(map, mapn, code);

			if(m == NULL){
				puthex(InvalidChar);
				prevHex = 1;
				continue;
			}
			for(j = 0; j < m->n; j++){
				unsigned long c = m->msx[j];

				if(c >= 0x20 && c <= 0x7E && charOffset == 0){
					if(prevHex && ishexcode(c))
						puthex(c);
					else{
						char b[2] = { (char)c, 0 };

						put(b);
						prevHex = 0;
						continue;
					}
					prevHex = 1;
				}else{
					puthex(c + charOffset);
					prevHex = 1;
				}
			}
		}
	}
}

/* Arabic: the letter pairs that are one glyph */
static const unsigned short arabicPairs[][3] = {
	{ 0x0644, 0x0627, 0xFEFB }, { 0x0644, 0x0623, 0xFEF7 },
	{ 0x0644, 0x0622, 0xFEF5 }, { 0x0644, 0x0625, 0xFEF9 },
	{ 0x0640, 0x064B, 0x064B }, { 0x0640, 0x064C, 0x064C },
	{ 0x0640, 0x064D, 0x064D }, { 0x0640, 0x064E, 0x064E },
	{ 0x0640, 0x064F, 0x064F }, { 0x0640, 0x0650, 0x0650 },
	{ 0x0640, 0x0651, 0x0651 }, { 0x0640, 0x0652, 0x0652 },
};

static int
istashkeel(unsigned c)
{
	return c >= 0x064B && c <= 0x0652;
}

static int
isarabicletter(unsigned c)
{
	static const unsigned short nonLetters[] = {
		0x066A, 0x060C, 0x0660, 0x0661, 0x0662, 0x0663, 0x0664, 0x0665,
		0x0666, 0x0667, 0x0668, 0x0669, 0x061B, 0x061F,
	};
	size_t i;

	if((c < 0x0600 || c > 0x06FF) && (c < 0x0750 || c > 0x077F) &&
	   (c < 0xFB50 || c > 0xFDFF) && (c < 0xFE70 || c > 0xFEFF))
		return 0;
	for(i = 0; i < sizeof nonLetters / sizeof nonLetters[0]; i++)
		if(nonLetters[i] == c)
			return 0;
	return 1;
}

/* a letter joins the one after (before) it, the vowel marks skipped */
static int
hasnext(const struct Units *s, int i)
{
	while(i < s->n - 1 && istashkeel(s->u[i + 1]))
		i++;
	return i < s->n - 1 && isarabicletter(s->u[i + 1]);
}

static int
hasprev(const struct Units *s, int i)
{
	while(i > 0 && istashkeel(s->u[i - 1]))
		i--;
	return i > 0 && isarabicletter(s->u[i - 1]);
}

enum { RightToLeft, LeftToRight, Neutral, Weak };

static int
charclass(unsigned c)
{
	if(c >= 0x30 && c <= 0x39)
		return Neutral;
	if((c >= 0x41 && c <= 0x5A) || (c >= 0x61 && c <= 0x7A))
		return LeftToRight;
	if((c >= 0x0600 && c <= 0x06FF) || (c >= 0x0750 && c <= 0x077F) ||
	   (c >= 0xFB50 && c <= 0xFDFF) || (c >= 0xFE70 && c <= 0xFEFF))
		return RightToLeft;
	return Weak;
}

/* the pairs joined, each letter in its form, then the right-to-left text
 * reversed (the runs of Latin letters and digits kept in their order) */
static void
arabic(struct Units *s)
{
	static struct Units t, o, run;
	int i, j, k, last;

	t.n = 0;
	for(i = 0; i < s->n; i++){
		int found = 0;

		if(i < s->n - 1)
			for(j = 0; j < (int)(sizeof arabicPairs / sizeof arabicPairs[0]); j++)
				if(arabicPairs[j][0] == s->u[i] && arabicPairs[j][1] == s->u[i + 1]){
					unit(&t, arabicPairs[j][2]);
					i++;
					found = 1;
					break;
				}
		if(!found)
			unit(&t, s->u[i]);
	}

	s->n = 0;
	for(i = 0; i < t.n; i++){
		int next = hasnext(&t, i), prev = hasprev(&t, i);

		for(j = 0; j < (int)(sizeof ArabicForms / sizeof ArabicForms[0]); j++)
			if(ArabicForms[j][0] == t.u[i])
				break;
		if(j == (int)(sizeof ArabicForms / sizeof ArabicForms[0]))
			unit(s, t.u[i]);
		else if(!next && !prev)
			unit(s, ArabicForms[j][1]);
		else if(!next)
			unit(s, ArabicForms[j][2]);
		else if(prev)
			unit(s, ArabicForms[j][3]);
		else
			unit(s, ArabicForms[j][4]);
	}

	/* out = the text so far, each right-to-left unit put in front, each run
	 * of left-to-right ones in front when the run ends */
	last = RightToLeft;
	o.n = 0;
	run.n = 0;
	for(i = 0; i < s->n; i++){
		int dir = charclass(s->u[i]);

		if(dir == LeftToRight || dir == Neutral)
			unit(&run, s->u[i]);
		else{
			if(last == LeftToRight || last == Neutral){
				if(o.n + run.n > MaxUnits)
					fail("text too long", NULL);
				memmove(o.u + run.n, o.u, o.n * sizeof o.u[0]);
				memcpy(o.u, run.u, run.n * sizeof o.u[0]);
				o.n += run.n;
				run.n = 0;
			}
			memmove(o.u + 1, o.u, o.n * sizeof o.u[0]);
			o.u[0] = s->u[i];
			if(++o.n > MaxUnits)
				fail("text too long", NULL);
		}
		last = dir;
	}
	if(run.n){
		memmove(o.u + run.n, o.u, o.n * sizeof o.u[0]);
		memcpy(o.u, run.u, run.n * sizeof o.u[0]);
		o.n += run.n;
	}
	for(k = 0; k < o.n; k++)
		s->u[k] = o.u[k];
	s->n = o.n;
}

static int
isin(const char *lang, const char *const *list)
{
	for(; *list; list++)
		if(strcmp(lang, *list) == 0)
			return 1;
	return 0;
}

#define MAP(m) m, sizeof m / sizeof m[0]

/* the value of a text in the character set of its language */
static void
convert(const char *lang, const char *value)
{
	static const char *const jap[] = { "JA", "JPN", NULL };
	static const char *const kor[] = { "KO", "KOR", NULL };
	static const char *const arb[] = { "AR", "ARA", NULL };
	static const char *const cyr[] = { "UK", "UKR", "RU", "RUS", NULL };
	static struct Units s;

	utf16(&s, (const unsigned char *)value, strlen(value));
	if(isin(lang, jap))
		mapchars(&s, MAP(MapJap));
	else if(isin(lang, kor))
		mapchars(&s, MAP(MapKor));
	else if(isin(lang, arb)){
		arabic(&s);
		mapchars(&s, MAP(MapArb));
	}else if(isin(lang, cyr))
		mapchars(&s, MAP(MapCyr));
	else
		mapchars(&s, MAP(MapLat));
}

static int
isword(int c)
{
	return isalnum((unsigned char)c) || c == '_';
}

static void
upper(char *s)
{
	for(; *s; s++)
		*s = (char)toupper((unsigned char)*s);
}

/* key = "value" from the leftmost place it matches */
static int
entry(const char *line, char *key, size_t keylen, const char **val, size_t *vallen)
{
	const char *p, *q, *k;

	for(p = line; *p; p++){
		q = p;
		while(*q == ' ' || *q == '\t' || *q == '\r' || *q == '\v' || *q == '\f')
			q++;
		k = q;
		while(isword(*q))
			q++;
		if(q == k || (size_t)(q - k) >= keylen)
			continue;
		memcpy(key, k, (size_t)(q - k));
		key[q - k] = 0;
		while(isspace((unsigned char)*q))
			q++;
		if(*q++ != '=')
			continue;
		while(isspace((unsigned char)*q))
			q++;
		if(*q++ != '"')
			continue;
		*val = q;
		while(*q && *q != '"')
			q++;
		if(*q != '"')
			continue;
		*vallen = (size_t)(q - *val);
		return 1;
	}
	return 0;
}

static int
textindex(const char *key)
{
	int i;

	for(i = 0; i < ntexts; i++)
		if(strcmp(texts[i], key) == 0)
			return i;
	if(ntexts == MaxTexts)
		fail("too many texts", NULL);
	texts[ntexts] = xstrdup(key);
	return ntexts++;
}

static struct Lang *
langof(const char *name)
{
	int i;

	for(i = 0; i < nlangs; i++)
		if(strcmp(langs[i].name, name) == 0)
			return &langs[i];
	if(nlangs == MaxLangs)
		fail("too many languages", NULL);
	strcpy(langs[nlangs].name, name);
	return &langs[nlangs++];
}

static void
parse(const char *path)
{
	FILE *f = fopen(path, "rb");
	char line[4096], lang[32] = "", key[256], value[4096];
	const char *v;
	size_t vn;

	if(f == NULL)
		fail("cannot open ", path);
	while(fgets(line, sizeof line, f)){
		char *p = line;

		line[strcspn(line, "\n")] = 0;
		while(*p == ' ' || *p == '\t')
			p++;
		if(*p == 0 || *p == '#' || *p == ';')
			continue;
		if(*p == '['){
			char *e, *q;

			p++;
			while(isspace((unsigned char)*p))
				p++;
			e = p;
			while(isword(*e))
				e++;
			q = e;
			while(isspace((unsigned char)*q))
				q++;
			if(e == p || e - p >= (long)sizeof lang || *q != ']'){
				fprintf(stderr, "msxloc: %s: invalid section: %s\n", path, line);
				continue;
			}
			memcpy(lang, p, (size_t)(e - p));
			lang[e - p] = 0;
			upper(lang);
			charOffset = 0;
			charSet.n = 0;
			continue;
		}
		if(!entry(p, key, sizeof key, &v, &vn) || vn >= sizeof value){
			/* a line of blanks (the \r of a CRLF file) is no text */
			if(p[strspn(p, " \t\r\v\f")] != 0)
				fprintf(stderr, "msxloc: %s: invalid text: %s\n", path, line);
			continue;
		}
		memcpy(value, v, vn);
		value[vn] = 0;
		upper(key);
		if(*p == '@'){
			if(strcmp(key, "OFFSET") == 0)
				charOffset = atoi(value);
			else if(strcmp(key, "CHARSET") == 0){
				if(strcmp(value, "UTF8") == 0 || strcmp(value, "ASCII") == 0)
					charSet.n = 0;
				else
					utf16(&charSet, (const unsigned char *)value, vn);
			}
		}else{
			struct Lang *l = langof(lang);
			int t = textindex(key);

			convert(lang, value);
			if(l->text[t] == NULL)
				l->text[t] = xstrdup(out);
			else{
				char *s = xmalloc(strlen(l->text[t]) + 2 + strlen(out) + 1);

				sprintf(s, "%s\\n%s", l->text[t], out);
				free(l->text[t]);
				l->text[t] = s;
			}
		}
	}
	fclose(f);
}

static void
datestring(char *b, size_t n)
{
	time_t t = time(NULL);

	strftime(b, n, "%Y-%m-%d %H:%M:%S", localtime(&t));
}

static void
defines(FILE *f, const char *date, const char *include)
{
	int i;

	fprintf(f, "// Generated by MSXgl on %s\n#pragma once\n#include \"core.h\"\n", date);
	if(include)
		fprintf(f, "#include \"%s\"\n", include);
	fprintf(f, "\n");
	if(include)
		return;
	fprintf(f, "// Language definition\n");
	for(i = 0; i < nlangs; i++)
		fprintf(f, "#define LANG_%s %d\n", langs[i].name, i);
	fprintf(f, "#define LANG_MAX %d\n\n", i);
	fprintf(f, "// Text ID definition\n");
	for(i = 0; i < ntexts; i++)
		fprintf(f, "#define TEXT_%s %d\n", texts[i], i);
	fprintf(f, "#define TEXT_MAX %d\n\n", i);
}

int
main(int argc, char **argv)
{
	const char *outpath = NULL, *name = "g_LocData";
	char date[32], defpath[1024];
	int i, j, split = 0, nfiles = 0;
	FILE *f;

	for(i = 1; i < argc; i++){
		if(strcmp(argv[i], "-o") == 0 && i + 1 < argc)
			outpath = argv[++i];
		else if(strcmp(argv[i], "-s") == 0 && i + 1 < argc)
			name = argv[++i];
		else if(strcmp(argv[i], "-split") == 0)
			split = 1;
		else if(argv[i][0] == '-')
			fail("usage: msxloc -o out.h [-s name] [-split] file.ini...", NULL);
		else{
			parse(argv[i]);
			nfiles++;
		}
	}
	if(outpath == NULL || nfiles == 0)
		fail("usage: msxloc -o out.h [-s name] [-split] file.ini...", NULL);
	datestring(date, sizeof date);

	if(split){
		const char *dot = strrchr(outpath, '.'), *slash = strrchr(outpath, '/');
		size_t stem = dot && (!slash || dot > slash) ? (size_t)(dot - outpath) : strlen(outpath);

		if(stem + 7 >= sizeof defpath)
			fail("path too long: ", outpath);
		sprintf(defpath, "%.*s_def.h", (int)stem, outpath);
		if((f = fopen(defpath, "wb")) == NULL)
			fail("cannot write ", defpath);
		defines(f, date, NULL);
		fprintf(f, "// Localization data table\nextern const c8* const %s[LANG_MAX][TEXT_MAX];\n", name);
		fclose(f);
	}
	if((f = fopen(outpath, "wb")) == NULL)
		fail("cannot write ", outpath);
	defines(f, date, split ? defpath : NULL);
	fprintf(f, "// Localization data table\nconst c8* const %s[LANG_MAX][TEXT_MAX] =\n{\n", name);
	for(i = 0; i < nlangs; i++){
		fprintf(f, "\t// %s\n\t{\n", langs[i].name);
		for(j = 0; j < ntexts; j++){
			if(langs[i].text[j] == NULL){
				fprintf(f, "\t\tNULL,");
				fprintf(stderr, "msxloc: text '%s' not defined for language '%s'\n", texts[j], langs[i].name);
			}else
				fprintf(f, "\t\t\"%s\",", langs[i].text[j]);
			fprintf(f, " // TEXT_%s\n", texts[j]);
		}
		fprintf(f, "\t},\n");
	}
	fprintf(f, "};");
	fclose(f);
	return 0;
}
