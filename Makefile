CC     = gcc
CFLAGS = -O2 -fopenmp -Wall
LDLIBS = -lm

SRC  = $(wildcard src/*.c)
BINS = $(patsubst src/%.c,bin/%,$(SRC))

.PHONY: all test clean

all: $(BINS)
	@echo "Build complete: $(if $(BINS),$(BINS),nothing to build yet)"

bin/%: src/%.c src/timer.h | bin
	$(CC) $(CFLAGS) $< -o $@ $(LDLIBS)

bin:
	mkdir -p bin

test: all
	@set -e; found=0; \
	for t in tests/*.sh; do \
	    [ -f "$$t" ] || continue; found=1; \
	    echo "== $$t"; sh "$$t"; \
	done; \
	[ $$found -eq 1 ] || echo "No tests yet."

clean:
	rm -rf bin
