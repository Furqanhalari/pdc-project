#!/bin/sh

PROG=./bin/sieve_seg
fail=0

check() {
    got=$($PROG "$1" $3 | awk '/^primes:/ {print $2}')
    if [ "$got" = "$2" ]; then
        echo "PASS  N=$1  seg=${3:-default}  primes=$got"
    else
        echo "FAIL  N=$1  seg=${3:-default}  expected=$2  got=$got"
        fail=1
    fi
}

for s in 1 2 3 7 64 ""; do
    check 0 0 $s
    check 1 0 $s
    check 2 1 $s
    check 10 4 $s
    check 100 25 $s
    check 1000 168 $s
done

for s in 1000 ""; do
    check 1000000 78498 $s
    check 10000000 664579 $s
    check 100000000 5761455 $s
done

exit $fail
