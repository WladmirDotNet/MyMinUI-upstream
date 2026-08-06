# Theme parser test -- builds and runs on the host (macOS/Linux), no SDL and no Docker.
CFLAGS = -std=gnu99 -Wall -Wextra -Wno-unused-parameter -I..

test: theme_test
	./theme_test

theme_test: theme_test.c ../theme.c ../theme.h
	$(CC) $(CFLAGS) theme_test.c ../theme.c -o theme_test

clean:
	rm -f theme_test
