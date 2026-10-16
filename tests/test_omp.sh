#!/bin/sh

PROG=${PROG:-./bin/sieve_omp}
SEQ=./bin/sieve_seq
MAX=$(nproc)
fail=0

check() {
    got=$($PROG "$1" "$3" $4 | awk '/^primes:/ {print $2}')
    if [ "$got" = "$2" ]; then
        echo "PASS  N=$1  threads=$3  seg=${4:-default}  primes=$got"
    else
        echo "FAIL  N=$1  threads=$3  seg=${4:-default}  expected=$2  got=$got"
        fail=1
    fi
}

for t in 1 2 4 $MAX; do
    for s in 1 7 64 ""; do
        check 0 0 $t $s
        check 1 0 $t $s
        check 2 1 $t $s
        check 10 4 $t $s
        check 100 25 $t $s
        check 1000 168 $t $s
    done
done

for n in 1000000:78498 10000000:664579 100000000:5761455; do
    N=${n%%:*}
    PI=${n##*:}
    ref=$($SEQ "$N" | awk '/^primes:/ {print $2}')
    if [ "$ref" != "$PI" ]; then
        echo "FAIL  sieve_seq N=$N  expected=$PI  got=$ref"
        fail=1
    fi
    for t in 1 2 4 $MAX; do
        check "$N" "$ref" $t
    done
done

got=$(OMP_NUM_THREADS=3 $PROG 1000000 | awk '/^threads:/ {t=$2} /^primes:/ {p=$2} END {print t, p}')
if [ "$got" = "3 78498" ]; then
    echo "PASS  OMP_NUM_THREADS=3  N=1000000  primes=78498"
else
    echo "FAIL  OMP_NUM_THREADS=3  N=1000000  expected=3 78498  got=$got"
    fail=1
fi

for sc in static static,1 dynamic,1 dynamic,4 dynamic,64 guided guided,16; do
    for n in 0:0 1:0 2:1 100:25 1000:168 10000000:664579; do
        N=${n%%:*}
        PI=${n##*:}
        for s in 7 ""; do
            got=$(OMP_SCHEDULE=$sc $PROG "$N" 4 $s | awk '/^primes:/ {print $2}')
            if [ "$got" = "$PI" ]; then
                echo "PASS  OMP_SCHEDULE=$sc  N=$N  seg=${s:-default}  primes=$got"
            else
                echo "FAIL  OMP_SCHEDULE=$sc  N=$N  seg=${s:-default}  expected=$PI  got=$got"
                fail=1
            fi
        done
    done
done

got=$(OMP_SCHEDULE=dynamic,16 $PROG 1000 2 | awk '/^schedule:/ {print $2}')
if [ "$got" = "dynamic,16" ]; then
    echo "PASS  OMP_SCHEDULE=dynamic,16 is used"
else
    echo "FAIL  OMP_SCHEDULE=dynamic,16  got=$got"
    fail=1
fi

exit $fail
