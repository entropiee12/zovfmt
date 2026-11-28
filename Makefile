CC ?= cc
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -pedantic -O2
CPPFLAGS ?= -Iinclude

SOURCES = src/main.c src/formatter.c
OBJECTS = $(SOURCES:.c=.o)

.PHONY: all clean

all: zovfmt

zovfmt: $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $(OBJECTS)

clean:
	rm -f $(OBJECTS) zovfmt
