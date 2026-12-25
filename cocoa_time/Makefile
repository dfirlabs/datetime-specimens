CC ?= clang
CFLAGS ?= -Wall -Wextra -O2 -fobjc-arc
LDFLAGS ?= -framework Foundation -framework CoreFoundation

generator: generator.m
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $<

clean:
	rm -f generator

.PHONY: clean
