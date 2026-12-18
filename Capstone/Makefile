CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c11

all: server client

server: server.c game.c io.c game.h io.h
	$(CC) $(CFLAGS) server.c game.c io.c -o server

client: client.c io.c io.h
	$(CC) $(CFLAGS) client.c io.c -o client

clean:
	rm -f server client

.PHONY: all clean
