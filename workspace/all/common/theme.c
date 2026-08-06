// UI theme: holds the 9 colours currently in effect and reads them from optional
// files on the card. It deliberately depends on neither SDL nor defines.h, which is
// what makes it possible to build and test this file on the host (see tests/).

#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <ctype.h>

#include "theme.h"

///////////////////////////////

const Theme THEME_DEFAULT_DARK = {
	.bg             = {0x00,0x00,0x00},
	.text           = {0xff,0xff,0xff},
	.text_muted     = {0x66,0x66,0x66},
	.surface        = {0x26,0x26,0x26},
	.selected_bg    = {0xff,0xff,0xff},
	.selected_text  = {0x00,0x00,0x00},
	.selected_muted = {0x99,0x99,0x99},
	.accent         = {0xd2,0xb4,0x6c},
	.alert          = {0xff,0x00,0x00},
};

const Theme THEME_DEFAULT_LIGHT = {
	.bg             = {0xff,0xff,0xff},
	.text           = {0x00,0x00,0x00},
	.text_muted     = {0x99,0x99,0x99},
	.surface        = {0xd9,0xd9,0xd9},
	.selected_bg    = {0x00,0x00,0x00},
	.selected_text  = {0xff,0xff,0xff},
	.selected_muted = {0xcc,0xcc,0xcc},
	.accent         = {0x8a,0x6a,0x12},
	.alert          = {0xcc,0x00,0x00},
};

#define THEME_PATH_MAX 512

static Theme theme_current = {
	.bg             = {0x00,0x00,0x00},
	.text           = {0xff,0xff,0xff},
	.text_muted     = {0x66,0x66,0x66},
	.surface        = {0x26,0x26,0x26},
	.selected_bg    = {0xff,0xff,0xff},
	.selected_text  = {0x00,0x00,0x00},
	.selected_muted = {0x99,0x99,0x99},
	.accent         = {0xd2,0xb4,0x6c},
	.alert          = {0xff,0x00,0x00},
};
static int  theme_which = THEME_DARK;
static char theme_state_path[THEME_PATH_MAX] = {0};
static char theme_dark_path[THEME_PATH_MAX]  = {0};
static char theme_light_path[THEME_PATH_MAX] = {0};

///////////////////////////////

static const struct { const char* key; size_t offset; } theme_keys[] = {
	{ "bg",             offsetof(Theme, bg)             },
	{ "text",           offsetof(Theme, text)           },
	{ "text_muted",     offsetof(Theme, text_muted)     },
	{ "surface",        offsetof(Theme, surface)        },
	{ "selected_bg",    offsetof(Theme, selected_bg)    },
	{ "selected_text",  offsetof(Theme, selected_text)  },
	{ "selected_muted", offsetof(Theme, selected_muted) },
	{ "accent",         offsetof(Theme, accent)         },
	{ "alert",          offsetof(Theme, alert)          },
};
#define THEME_KEY_COUNT (sizeof(theme_keys)/sizeof(theme_keys[0]))

static int hexDigit(char c) {
	if (c>='0' && c<='9') return c - '0';
	if (c>='a' && c<='f') return c - 'a' + 10;
	if (c>='A' && c<='F') return c - 'A' + 10;
	return -1;
}

// "aabbcc" -> colour. Returns 0 unless it is exactly 6 hex digits.
static int parseHex(const char* s, ThemeColor* out) {
	int v[6];
	for (int i=0; i<6; i++) {
		if (s[i]=='\0') return 0;
		v[i] = hexDigit(s[i]);
		if (v[i]<0) return 0;
	}
	if (s[6]!='\0') return 0;
	out->r = (uint8_t)(v[0]*16 + v[1]);
	out->g = (uint8_t)(v[2]*16 + v[3]);
	out->b = (uint8_t)(v[4]*16 + v[5]);
	return 1;
}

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
	if (len >= THEME_PATH_MAX) len = THEME_PATH_MAX-1;
	memcpy(dst, src, len);
	dst[len] = '\0';
}

///////////////////////////////

int THEME_applyLine(Theme* theme, const char* line) {
	if (!theme || !line) return 0;

	const char* eq = strchr(line, '=');
	if (!eq) return 0;

	char key[32];
	char val[32];
	trimInto(key, sizeof(key), line, (size_t)(eq - line));
	trimInto(val, sizeof(val), eq+1, strlen(eq+1));

	if (key[0]=='\0' || key[0]=='#') return 0;

	ThemeColor color;
	if (!parseHex(val, &color)) return 0;

	for (size_t i=0; i<THEME_KEY_COUNT; i++) {
		if (strcmp(key, theme_keys[i].key)==0) {
			*(ThemeColor*)((char*)theme + theme_keys[i].offset) = color;
			return 1;
		}
	}
	return 0;
}

void THEME_applyFile(Theme* theme, const char* path) {
	if (!theme || !path || path[0]=='\0') return;
	FILE* file = fopen(path, "r");
	if (!file) return;

	char line[256];
	while (fgets(line, sizeof(line), file)) {
		THEME_applyLine(theme, line);
	}
	fclose(file);
}

int THEME_readState(const char* path) {
	if (!path || path[0]=='\0') return THEME_DARK;
	FILE* file = fopen(path, "r");
	if (!file) return THEME_DARK;

	char line[32] = {0};
	char* got = fgets(line, sizeof(line), file);
	fclose(file);
	if (!got) return THEME_DARK;

	char value[32];
	trimInto(value, sizeof(value), line, strlen(line));
	if (strcmp(value, "light")==0) return THEME_LIGHT;
	return THEME_DARK;
}

void THEME_writeState(const char* path, int which) {
	if (!path || path[0]=='\0') return;
	FILE* file = fopen(path, "w");
	if (!file) return;
	fputs(which==THEME_LIGHT ? "light\n" : "dark\n", file);
	fclose(file);
}

///////////////////////////////

static void THEME_reload(void) {
	if (theme_which==THEME_LIGHT) {
		theme_current = THEME_DEFAULT_LIGHT;
		THEME_applyFile(&theme_current, theme_light_path);
	}
	else {
		theme_current = THEME_DEFAULT_DARK;
		THEME_applyFile(&theme_current, theme_dark_path);
	}
}

void THEME_init(const char* state_path, const char* dark_path, const char* light_path) {
	copyPath(theme_state_path, state_path);
	copyPath(theme_dark_path, dark_path);
	copyPath(theme_light_path, light_path);

	theme_which = THEME_readState(theme_state_path);
	THEME_reload();
}

const Theme* THEME_get(void) { return &theme_current; }
int THEME_current(void) { return theme_which; }

void THEME_select(int which) {
	theme_which = (which==THEME_LIGHT) ? THEME_LIGHT : THEME_DARK;
	THEME_writeState(theme_state_path, theme_which);
	THEME_reload();
}

ThemeColor THEME_role(int role) {
	switch (role) {
		case ROLE_BG:             return theme_current.bg;
		case ROLE_TEXT:           return theme_current.text;
		case ROLE_TEXT_MUTED:     return theme_current.text_muted;
		case ROLE_SURFACE:        return theme_current.surface;
		case ROLE_SELECTED_BG:    return theme_current.selected_bg;
		case ROLE_SELECTED_TEXT:  return theme_current.selected_text;
		case ROLE_SELECTED_MUTED: return theme_current.selected_muted;
		case ROLE_ACCENT:         return theme_current.accent;
		case ROLE_ALERT:          return theme_current.alert;
		default:                  return theme_current.bg;
	}
}
