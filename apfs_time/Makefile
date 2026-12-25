CC ?= clang
CFLAGS ?= -Wall -Wextra -O2 -std=c11

generator: generator.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f generator

.PHONY: clean
