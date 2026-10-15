#!/bin/sh

PROG=./bin/sieve_seq
fail=0

check() {
    got=$($PROG "$1" | awk '/^primes:/ {print $2}')
    if [ "$got" = "$2" ]; then
        echo "PASS  N=$1  primes=$got"
    else
        echo "FAIL  N=$1  expected=$2  got=$got"
        fail=1
    fi
}

check 0 0
check 1 0
check 2 1
check 10 4
check 100 25

check 1000000 78498
check 10000000 664579
check 100000000 5761455

exit $fail
