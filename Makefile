.PHONY: release debug run clean

CFLAGS ?= -std=c99
LDFLAGS += -lm -lraylib

release: CFLAGS := $(CFLAGS) -O3
release: kalk

debug: CFLAGS := $(CFLAGS) -g -O0 -Wall -Wpedantic
debug: kalk

kalk: main.c
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

run: kalk
	./$<

clean:
	rm -f kalk
