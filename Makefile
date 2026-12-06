CC ?= gcc
CFLAGS ?= -Wall -Wextra -O2

.PHONY: all

all: hello utsbox pidbox minibox cgsetup

hello: hello.c
	$(CC) $(CFLAGS) -o $@ $<

utsbox: utsbox.c
	$(CC) $(CFLAGS) -o $@ $<

pidbox: pidbox.c
	$(CC) $(CFLAGS) -o $@ $<

minibox: minibox.c
	$(CC) $(CFLAGS) -o $@ $<

cgsetup: cgsetup.c
	$(CC) $(CFLAGS) -o $@ $<