#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include "lang.h"

static int failures = 0;

static void check(int cond, const char* what) {
	if (cond) { printf("  ok   %s\n", what); }
	else      { printf("  FAIL %s\n", what); failures++; }
}

static void write_file(const char* path, const char* content) {
	FILE* f = fopen(path, "w");
	fputs(content, f);
	fclose(f);
}

static void test_defaults(void) {
	printf("defaults\n");
	unlink("/tmp/lang_test_state");
	LANG_init("/tmp/lang_test_state", "/tmp/lang_test_no_dir");
	check(LANG_current()==LANG_EN, "missing state defaults to en");
	const char* en_lit = "Continue";
	check(LANG_get(en_lit)==en_lit, "en returns the input pointer itself");
	check(strcmp(LANG_get("Continue"),"Continue")==0, "en returns the literal");
	check(strcmp(LANG_nativeName(LANG_EN),"English")==0, "en native name");
	check(strcmp(LANG_nativeName(LANG_PT),"Português")==0, "pt native name");
	check(strcmp(LANG_nativeName(LANG_IT),"Italiano")==0, "it native name");
	check(strcmp(LANG_nativeName(99),"English")==0, "out-of-range native name is en");
}

static void test_state(void) {
	printf("state\n");
	write_file("/tmp/lang_test_state", "pt\n");
	check(LANG_readState("/tmp/lang_test_state")==LANG_PT, "pt state read");
	write_file("/tmp/lang_test_state", "it\n");
	check(LANG_readState("/tmp/lang_test_state")==LANG_IT, "it state read");
	write_file("/tmp/lang_test_state", "banana\n");
	check(LANG_readState("/tmp/lang_test_state")==LANG_EN, "garbage state is en");
	write_file("/tmp/lang_test_state", "");
	check(LANG_readState("/tmp/lang_test_state")==LANG_EN, "empty state is en");
	check(LANG_readState("/tmp/lang_test_missing")==LANG_EN, "missing state is en");
	LANG_writeState("/tmp/lang_test_state", LANG_IT);
	check(LANG_readState("/tmp/lang_test_state")==LANG_IT, "write then read round-trips");
}

static void test_apply(void) {
	printf("apply\n");
	write_file("/tmp/lang_test_state", "pt\n");
	LANG_init("/tmp/lang_test_state", "/tmp/lang_test_no_dir"); // pt active, no file
	check(strcmp(LANG_get("Continue"),"Continue")==0, "missing file falls back per string");

	check(LANG_applyLine("Continue=Continuar")==1, "valid line applies");
	check(strcmp(LANG_get("Continue"),"Continuar")==0, "translation returned");
	check(LANG_applyLine("  Save = Salvar  ")==1, "surrounding spaces tolerated");
	check(strcmp(LANG_get("Save"),"Salvar")==0, "trimmed key/value");
	check(LANG_applyLine("Disc %i=Disco %i")==1, "template key applies");
	check(strcmp(LANG_get("Disc %i"),"Disco %i")==0, "template returned");
	check(LANG_applyLine("Quicksave created,\\npowering off=Save rápido,\\ndesligando")==1,
		"escaped newline key applies");
	check(strcmp(LANG_get("Quicksave created,\npowering off"),"Save rápido,\ndesligando")==0,
		"escaped newline unescaped on both sides");

	// everything below must be ignored
	check(LANG_applyLine("")==0, "empty line ignored");
	check(LANG_applyLine("   ")==0, "blank line ignored");
	check(LANG_applyLine("# Save=Salvar")==0, "comment ignored");
	check(LANG_applyLine("Save")==0, "line without = ignored");
	check(LANG_applyLine("Save=")==0, "empty value ignored");
	check(LANG_applyLine("=Salvar")==0, "empty key ignored");
	check(strcmp(LANG_get("Load"),"Load")==0, "untouched key still english");

	check(LANG_applyLine("Continue=Continuar2")==1, "redefine applies");
	check(strcmp(LANG_get("Continue"),"Continuar2")==0, "latest value wins");

	// switching to en short-circuits the lookup even with a live table
	LANG_select(LANG_EN);
	LANG_applyLine("Continue=Continuar3"); // insert AFTER the switch: table is live
	check(strcmp(LANG_get("Continue"),"Continue")==0, "en ignores table");
	// and back to pt (state persisted by select; table reloads from file: missing)
	LANG_select(LANG_PT);
	check(strcmp(LANG_get("Continue"),"Continue")==0, "reload from missing file resets table");
}

static void test_apply_file(void) {
	printf("applyFile\n");
	mkdir("/tmp/lang_test_res", 0777); // may fail if it already exists: ok
	write_file("/tmp/lang_test_res/lang-pt.txt",
		"# comentário no topo\n"
		"Continue=Continuar\n"
		"\n"
		"lixo sem igual\n"
		"Quit=Sair\r\n"
		"No cheat file loaded.\\n\\n=Nenhum arquivo de trapaças.\\n\\n\n");
	write_file("/tmp/lang_test_state", "pt\n");
	LANG_init("/tmp/lang_test_state", "/tmp/lang_test_res");
	check(strcmp(LANG_get("Continue"),"Continuar")==0, "file line applied");
	check(strcmp(LANG_get("Quit"),"Sair")==0, "CRLF line parsed");
	check(strcmp(LANG_get("No cheat file loaded.\n\n"),"Nenhum arquivo de trapaças.\n\n")==0,
		"trailing escaped newlines survive trim");
	check(strcmp(LANG_get("Load"),"Load")==0, "key absent from file falls back");
}

static void test_stress(void) {
	printf("stress\n");
	write_file("/tmp/lang_test_state", "pt\n");
	LANG_init("/tmp/lang_test_state", "/tmp/lang_test_no_dir");
	char line[128], key[64], val[64];
	for (int i=0; i<800; i++) {
		sprintf(key, "String number %i", i);
		sprintf(val, "Texto número %i", i);
		sprintf(line, "%s=%s", key, val);
		LANG_applyLine(line);
	}
	int ok = 1, fallback_ok = 1;
	for (int i=0; i<768; i++) { // LANG_HASH_SIZE*3/4 survive; beyond the cap, fallback
		sprintf(key, "String number %i", i);
		sprintf(val, "Texto número %i", i);
		if (strcmp(LANG_get(key), val)!=0) ok = 0;
	}
	for (int i=768; i<800; i++) {
		sprintf(key, "String number %i", i);
		if (strcmp(LANG_get(key), key)!=0) fallback_ok = 0;
	}
	check(ok, "768 entries (75%% of the hash) survive");
	check(fallback_ok, "beyond the cap, entries fall back to english");
	check(strcmp(LANG_get("never inserted"),"never inserted")==0, "miss returns input");
}

int main(void) {
	test_defaults();
	test_state();
	test_apply();
	test_apply_file();
	test_stress();
	printf("\n%s (%d failures)\n", failures ? "FAILED" : "PASSED", failures);
	return failures ? 1 : 0;
}
