# Makefile for the Parallel Sieve of Eratosthenes project.
# Usage:  make        -> build every program in src/ into bin/
#         make test   -> build, then run the correctness tests
#         make clean  -> delete everything the build produced

# The C compiler.
CC     = gcc
# -O2: optimise; -fopenmp: enable OpenMP pragmas and link the OpenMP runtime (libgomp); -Wall: warnings.
CFLAGS = -O2 -fopenmp -Wall
# Maths library (for sqrt); must come after the source file on the command line.
LDLIBS = -lm

# Every .c file in src/ (e.g. src/sieve_seq.c), and the matching program name: src/foo.c -> bin/foo.
SRC  = $(wildcard src/*.c)
BINS = $(patsubst src/%.c,bin/%,$(SRC))

# These targets are commands, not files, so make must always run them.
.PHONY: all test clean

all: $(BINS)
	@echo "Build complete: $(if $(BINS),$(BINS),nothing to build yet)"

# Pattern rule: build bin/foo from src/foo.c. Rebuilds if timer.h changes too.
bin/%: src/%.c src/timer.h | bin
	$(CC) $(CFLAGS) $< -o $@ $(LDLIBS)

# Create bin/ if it does not exist ("|" = order-only: its timestamp is ignored).
bin:
	mkdir -p bin

# Run every test script in tests/. Fails (non-zero exit) if any test fails.
test: all
	@set -e; found=0; \
	for t in tests/*.sh; do \
	    [ -f "$$t" ] || continue; found=1; \
	    echo "== $$t"; sh "$$t"; \
	done; \
	[ $$found -eq 1 ] || echo "No tests yet."

clean:
	rm -rf bin
