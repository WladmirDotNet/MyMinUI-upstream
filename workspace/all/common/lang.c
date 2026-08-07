// UI translations: msgid-style lookup -- the English literal in the code IS the key.
// The active language's translations live in a hash table built once at boot from
// <lang_dir>/lang-<id>.txt. English needs no table: the input is returned as-is.
// It deliberately depends on neither SDL nor defines.h, which is what makes it
// possible to build and test this file on the host (see tests/lang_test.c).

#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <ctype.h>

#include "lang.h"

///////////////////////////////

#define LANG_PATH_MAX   512
#define LANG_LINE_MAX   1024
#define LANG_HASH_SIZE  1024          // power of two, ~5x the expected key count
#define LANG_KEY_ARENA  (16*1024)     // all English keys of one file
#define LANG_VAL_ARENA  (24*1024)     // all translations of one file

static const char* lang_hash_keys[LANG_HASH_SIZE]; // open addressing
static const char* lang_hash_vals[LANG_HASH_SIZE];
static char lang_key_arena[LANG_KEY_ARENA];
static char lang_val_arena[LANG_VAL_ARENA];
static int  lang_key_used = 0;
static int  lang_val_used = 0;
static int  lang_entry_count = 0;

static int  lang_which = LANG_EN;
static char lang_state_path[LANG_PATH_MAX] = {0};
static char lang_dir[LANG_PATH_MAX] = {0};

static const char* const lang_ids[LANG_COUNT]   = { "en", "pt", "it" };
static const char* const lang_names[LANG_COUNT] = { "English", "Português", "Italiano" };

///////////////////////////////

// Copies src into dst with surrounding whitespace stripped. dst needs cap bytes.
static void trimInto(char* dst, size_t cap, const char* src, size_t len) {
	while (len>0 && isspace((unsigned char)*src)) { src++; len--; }
	while (len>0 && isspace((unsigned char)src[len-1])) len--;
	if (len >= cap) len = cap-1;
	memcpy(dst, src, len);
	dst[len] = '\0';
}

static void copyPath(char* dst, const char* src) {
	if (!src) { dst[0] = '\0'; return; }
	size_t len = strlen(src);
	if (len >= LANG_PATH_MAX) len = LANG_PATH_MAX-1;
	memcpy(dst, src, len);
	dst[len] = '\0';
}

// djb2-xor
static unsigned lang_hash(const char* s) {
	unsigned h = 5381;
	while (*s) h = ((h<<5) + h) ^ (unsigned char)*s++;
	return h & (LANG_HASH_SIZE-1);
}

static void lang_insert(const char* key, const char* val) {
	unsigned i = lang_hash(key);
	while (lang_hash_keys[i]) {
		if (strcmp(lang_hash_keys[i], key)==0) { lang_hash_vals[i] = val; return; }
		i = (i+1) & (LANG_HASH_SIZE-1);
	}
	if (lang_entry_count >= (LANG_HASH_SIZE*3)/4) return; // full: drop, fallback covers
	lang_hash_keys[i] = key;
	lang_hash_vals[i] = val;
	lang_entry_count++;
}

static const char* lang_lookup(const char* key) {
	unsigned i = lang_hash(key);
	while (lang_hash_keys[i]) {
		if (strcmp(lang_hash_keys[i], key)==0) return lang_hash_vals[i];
		i = (i+1) & (LANG_HASH_SIZE-1);
	}
	return NULL;
}

// Copies src into the arena, converting the two-char sequence \n to a real
// newline. Returns NULL when the arena is full.
static char* arenaPut(char* arena, int* used, int cap, const char* src) {
	int len = (int)strlen(src);
	if (*used + len + 1 > cap) return NULL;
	char* dst = arena + *used;
	char* out = dst;
	for (int i=0; i<len; i++) {
		if (src[i]=='\\' && i+1<len && src[i+1]=='n') { *out++ = '\n'; i++; }
		else *out++ = src[i];
	}
	*out = '\0';
	*used += (int)(out - dst) + 1;
	return dst;
}

///////////////////////////////

int LANG_applyLine(const char* line) {
	if (!line) return 0;

	const char* eq = strchr(line, '=');
	if (!eq) return 0;

	char key[LANG_LINE_MAX];
	char val[LANG_LINE_MAX];
	trimInto(key, sizeof(key), line, (size_t)(eq - line));
	trimInto(val, sizeof(val), eq+1, strlen(eq+1));

	if (key[0]=='\0' || key[0]=='#') return 0;
	if (val[0]=='\0') return 0;

	char* k = arenaPut(lang_key_arena, &lang_key_used, LANG_KEY_ARENA, key);
	char* v = arenaPut(lang_val_arena, &lang_val_used, LANG_VAL_ARENA, val);
	if (!k || !v) return 0;
	lang_insert(k, v);
	return 1;
}

void LANG_applyFile(const char* path) {
	if (!path || path[0]=='\0') return;
	FILE* file = fopen(path, "r");
	if (!file) return;

	char line[LANG_LINE_MAX];
	while (fgets(line, sizeof(line), file)) {
		LANG_applyLine(line);
	}
	fclose(file);
}

int LANG_readState(const char* path) {
	if (!path || path[0]=='\0') return LANG_EN;
	FILE* file = fopen(path, "r");
	if (!file) return LANG_EN;

	char line[32] = {0};
	char* got = fgets(line, sizeof(line), file);
	fclose(file);
	if (!got) return LANG_EN;

	char value[32];
	trimInto(value, sizeof(value), line, strlen(line));
	if (strcmp(value, "pt")==0) return LANG_PT;
	if (strcmp(value, "it")==0) return LANG_IT;
	return LANG_EN;
}

void LANG_writeState(const char* path, int which) {
	if (!path || path[0]=='\0') return;
	if (which<0 || which>=LANG_COUNT) which = LANG_EN;
	FILE* file = fopen(path, "w");
	if (!file) return;
	fputs(lang_ids[which], file);
	fputc('\n', file);
	fclose(file);
}

///////////////////////////////

static void LANG_reload(void) {
	memset(lang_hash_keys, 0, sizeof(lang_hash_keys));
	memset(lang_hash_vals, 0, sizeof(lang_hash_vals));
	lang_key_used = lang_val_used = lang_entry_count = 0;

	if (lang_which==LANG_EN) return;

	char path[LANG_PATH_MAX];
	snprintf(path, sizeof(path), "%s/lang-%s.txt", lang_dir, lang_ids[lang_which]);
	LANG_applyFile(path);
}

void LANG_init(const char* state_path, const char* lang_dir_) {
	copyPath(lang_state_path, state_path);
	copyPath(lang_dir, lang_dir_);

	lang_which = LANG_readState(lang_state_path);
	LANG_reload();
}

int LANG_current(void) { return lang_which; }

void LANG_select(int which) {
	lang_which = (which>=0 && which<LANG_COUNT) ? which : LANG_EN;
	LANG_writeState(lang_state_path, lang_which);
	LANG_reload();
}

const char* LANG_get(const char* english) {
	if (!english) return english;
	if (lang_which==LANG_EN) return english;
	const char* tr = lang_lookup(english);
	return tr ? tr : english;
}

const char* LANG_nativeName(int which) {
	if (which<0 || which>=LANG_COUNT) which = LANG_EN;
	return lang_names[which];
}
