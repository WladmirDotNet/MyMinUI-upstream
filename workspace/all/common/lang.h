#ifndef __lang_h__
#define __lang_h__

#ifdef __cplusplus
extern "C" {
#endif

#define LANG_EN 0
#define LANG_PT 1
#define LANG_IT 2
#define LANG_COUNT 3

// Main API.
// The paths are passed in from outside so that this module does not need
// defines.h (which pulls in platform.h and SDL) and can be built and tested
// on the host.
void        LANG_init(const char* state_path, const char* lang_dir);
int         LANG_current(void);
void        LANG_select(int which); // switches the state, persists it and reloads

// Translation of an English UI literal for the current language.
// Returns the input itself when the language is English or the key is unknown.
const char* LANG_get(const char* english);

// Native name of a language, for the selector: English / Português / Italiano.
const char* LANG_nativeName(int which);

// Exposed for testing -- they act on global state, like THEME_* reload paths
int  LANG_applyLine(const char* line); // 1 = applied, 0 = ignored
void LANG_applyFile(const char* path);
int  LANG_readState(const char* path);   // LANG_EN when missing or invalid
void LANG_writeState(const char* path, int which);

#define _(s) ((char*)LANG_get(s))

#ifdef __cplusplus
}
#endif

#endif // __lang_h__
