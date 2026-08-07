CFLAGS = -std=gnu99 -Wall -Wextra -Wno-unused-parameter -I..

test: theme_test lang_test
	./theme_test
	./lang_test

theme_test: theme_test.c ../theme.c ../theme.h
	$(CC) $(CFLAGS) theme_test.c ../theme.c -o theme_test

lang_test: lang_test.c ../lang.c ../lang.h
	$(CC) $(CFLAGS) lang_test.c ../lang.c -o lang_test

clean:
	rm -f theme_test lang_test
