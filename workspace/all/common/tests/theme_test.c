#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "theme.h"

static int failures = 0;

static void check(int cond, const char* what) {
	if (cond) { printf("  ok   %s\n", what); }
	else      { printf("  FAIL %s\n", what); failures++; }
}

static int same(ThemeColor a, uint8_t r, uint8_t g, uint8_t b) {
	return a.r==r && a.g==g && a.b==b;
}

static void write_file(const char* path, const char* content) {
	FILE* f = fopen(path, "w");
	fputs(content, f);
	fclose(f);
}

static void test_defaults(void) {
	printf("defaults\n");
	check(same(THEME_DEFAULT_DARK.bg, 0x00,0x00,0x00), "dark bg is black");
	check(same(THEME_DEFAULT_DARK.text, 0xff,0xff,0xff), "dark text is white");
	check(same(THEME_DEFAULT_LIGHT.bg, 0xff,0xff,0xff), "light bg is white");
	check(same(THEME_DEFAULT_LIGHT.text, 0x00,0x00,0x00), "light text is black");
	check(same(THEME_DEFAULT_LIGHT.accent, 0x8a,0x6a,0x12), "light accent is dark gold");
}

static void test_apply_line(void) {
	printf("applyLine\n");
	Theme t = THEME_DEFAULT_DARK;

	check(THEME_applyLine(&t, "bg=ffffff") == 1, "valid line applies");
	check(same(t.bg, 0xff,0xff,0xff), "bg became white");

	check(THEME_applyLine(&t, "text=AABBCC") == 1, "uppercase hex applies");
	check(same(t.text, 0xaa,0xbb,0xcc), "text became aabbcc");

	check(THEME_applyLine(&t, "  accent = 8a6a12  ") == 1, "surrounding spaces tolerated");
	check(same(t.accent, 0x8a,0x6a,0x12), "accent parsed with spaces");

	// everything below must be ignored, leaving the theme untouched
	Theme before = t;
	check(THEME_applyLine(&t, "") == 0, "empty line ignored");
	check(THEME_applyLine(&t, "   ") == 0, "blank line ignored");
	check(THEME_applyLine(&t, "# bg=000000") == 0, "comment ignored");
	check(THEME_applyLine(&t, "bg") == 0, "line without = ignored");
	check(THEME_applyLine(&t, "bg=") == 0, "empty value ignored");
	check(THEME_applyLine(&t, "bg=fff") == 0, "3-digit hex ignored");
	check(THEME_applyLine(&t, "bg=#ffffff") == 0, "leading # in value ignored");
	check(THEME_applyLine(&t, "bg=gg0000") == 0, "non-hex ignored");
	check(THEME_applyLine(&t, "bg=ffffffff") == 0, "8-digit hex ignored");
	check(THEME_applyLine(&t, "nosuchkey=ffffff") == 0, "unknown key ignored");
	check(memcmp(&before, &t, sizeof(Theme)) == 0, "no field changed by invalid lines");
}

static void test_apply_file(void) {
	printf("applyFile\n");
	Theme t = THEME_DEFAULT_DARK;
	THEME_applyFile(&t, "/tmp/theme_test_missing.txt");
	check(memcmp(&THEME_DEFAULT_DARK, &t, sizeof(Theme)) == 0, "missing file leaves defaults");

	write_file("/tmp/theme_test_empty.txt", "");
	t = THEME_DEFAULT_DARK;
	THEME_applyFile(&t, "/tmp/theme_test_empty.txt");
	check(memcmp(&THEME_DEFAULT_DARK, &t, sizeof(Theme)) == 0, "empty file leaves defaults");

	write_file("/tmp/theme_test_partial.txt",
		"# so o dourado\n"
		"accent=b8860b\n"
		"\n"
		"lixo sem igual\n"
		"bg=zzzzzz\n");
	t = THEME_DEFAULT_DARK;
	THEME_applyFile(&t, "/tmp/theme_test_partial.txt");
	check(same(t.accent, 0xb8,0x86,0x0b), "partial override applied");
	check(same(t.bg, 0x00,0x00,0x00), "invalid value left default");
	check(same(t.text, 0xff,0xff,0xff), "untouched key left default");

	write_file("/tmp/theme_test_crlf.txt", "bg=112233\r\ntext=445566\r\n");
	t = THEME_DEFAULT_DARK;
	THEME_applyFile(&t, "/tmp/theme_test_crlf.txt");
	check(same(t.bg, 0x11,0x22,0x33), "CRLF line parsed");
	check(same(t.text, 0x44,0x55,0x66), "second CRLF line parsed");
}

static void test_state(void) {
	printf("state\n");
	unlink("/tmp/theme_test_state");
	check(THEME_readState("/tmp/theme_test_state") == THEME_DARK, "missing state is dark");

	write_file("/tmp/theme_test_state", "light\n");
	check(THEME_readState("/tmp/theme_test_state") == THEME_LIGHT, "light state read");

	write_file("/tmp/theme_test_state", "dark\n");
	check(THEME_readState("/tmp/theme_test_state") == THEME_DARK, "dark state read");

	write_file("/tmp/theme_test_state", "banana\n");
	check(THEME_readState("/tmp/theme_test_state") == THEME_DARK, "garbage state falls back to dark");

	write_file("/tmp/theme_test_state", "");
	check(THEME_readState("/tmp/theme_test_state") == THEME_DARK, "empty state falls back to dark");

	THEME_writeState("/tmp/theme_test_state", THEME_LIGHT);
	check(THEME_readState("/tmp/theme_test_state") == THEME_LIGHT, "write then read round-trips");
}

int main(void) {
	test_defaults();
	test_apply_line();
	test_apply_file();
	test_state();
	printf("\n%s (%d failures)\n", failures ? "FAILED" : "PASSED", failures);
	return failures ? 1 : 0;
}
