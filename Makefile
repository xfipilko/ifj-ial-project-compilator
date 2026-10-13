CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -pedantic

.PHONY: all clean test

all:
		$(CC) $(CFLAGS) src/main.c src/error.c -o ifj26

clean:
		rm -f ifj26

test: all
		@bash tests/run_tests.sh
