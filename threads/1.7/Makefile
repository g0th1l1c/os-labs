CC = gcc
CFLAGS = -Wall -Wextra -std=c11

all: libuthread.a example

uthread.o: uthread.c uthread.h
	$(CC) $(CFLAGS) -c uthread.c

libuthread.a: uthread.o
	ar rcs $@ $^

example: example.c uthread.h libuthread.a
	$(CC) $(CFLAGS) example.c -L. -luthread -o $@

clean:
	rm -f uthread.o libuthread.a example

.PHONY: all clean
