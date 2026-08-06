#ifndef __theme_h__
#define __theme_h__

#include <stdint.h>

#define THEME_DARK  0
#define THEME_LIGHT 1

typedef struct { uint8_t r, g, b; } ThemeColor;

typedef struct {
	ThemeColor bg;
	ThemeColor text;
	ThemeColor text_muted;
	ThemeColor surface;
	ThemeColor selected_bg;
	ThemeColor selected_text;
	ThemeColor selected_muted;
	ThemeColor accent;
	ThemeColor alert;
} Theme;

enum {
	ROLE_NONE = 0,
	ROLE_BG,
	ROLE_TEXT,
	ROLE_TEXT_MUTED,
	ROLE_SURFACE,
	ROLE_SELECTED_BG,
	ROLE_SELECTED_TEXT,
	ROLE_SELECTED_MUTED,
	ROLE_ACCENT,
	ROLE_ALERT,
};

extern const Theme THEME_DEFAULT_DARK;
extern const Theme THEME_DEFAULT_LIGHT;

// Main API.
// The paths are passed in from outside so that this module does not need
// defines.h (which pulls in platform.h and SDL) and can be built and tested
// on the host.
void         THEME_init(const char* state_path, const char* dark_path, const char* light_path);
const Theme* THEME_get(void);
int          THEME_current(void);
void         THEME_select(int which); // switches the state, persists it and reloads the colours

// Colour of one role in the theme currently in effect
ThemeColor   THEME_role(int role);

// Exposed for testing -- they act on a Theme passed in, no global state
int  THEME_applyLine(Theme* theme, const char* line); // 1 = applied, 0 = ignored
void THEME_applyFile(Theme* theme, const char* path);
int  THEME_readState(const char* path);               // THEME_DARK when missing or invalid
void THEME_writeState(const char* path, int which);

#endif // __theme_h__
