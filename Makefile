CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -pedantic

all:
		$(CC) $(CFLAGS) src/main.c -o ifj26

clean:
		rm -f ifj26
