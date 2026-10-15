#!/bin/sh
# test_seq.sh - check bin/sieve_seq against the known prime counts pi(N).
# Run by `make test` (or directly: sh tests/test_seq.sh). Exits non-zero on any failure.

PROG=./bin/sieve_seq
fail=0

# check N EXPECTED: run the program, pull the number from its "primes:" line, compare.
check() {
    got=$($PROG "$1" | awk '/^primes:/ {print $2}')
    if [ "$got" = "$2" ]; then
        echo "PASS  N=$1  primes=$got"
    else
        echo "FAIL  N=$1  expected=$2  got=$got"
        fail=1
    fi
}

# Edge cases: no primes below 2; 2 is the first prime; small values checked by hand.
check 0 0
check 1 0
check 2 1
check 10 4                # 2 3 5 7
check 100 25

# Known values (table in CLAUDE.md).
check 1000000 78498
check 10000000 664579
check 100000000 5761455

exit $fail
