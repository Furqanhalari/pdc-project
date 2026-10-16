#!/bin/bash

set -u
cd "$(dirname "$0")/.." || exit 1

RUNS=${RUNS:-5}
NS=${NS:-"100000000 1000000000"}
CORES=$(lscpu -p=core,socket | grep -v '^#' | sort -u | wc -l)
MAX_THREADS=${MAX_THREADS:-$CORES}
RAW=results/benchmark_runs.csv
OUT=results/benchmark.csv

export OMP_PLACES=cores OMP_PROC_BIND=close
unset OMP_SCHEDULE

expected() {
    case $1 in
        1000000) echo 78498 ;;
        10000000) echo 664579 ;;
        100000000) echo 5761455 ;;
        1000000000) echo 50847534 ;;
        10000000000) echo 455052511 ;;
        *) echo "" ;;
    esac
}

for n in $NS; do
    if [ -z "$(expected "$n")" ]; then
        echo "error: no known prime count for N=$n" >&2
        exit 1
    fi
done

THREADS=""
t=1
while [ "$t" -le "$MAX_THREADS" ]; do
    THREADS="$THREADS $t"
    last=$t
    t=$((t * 2))
done
[ "$last" -ne "$MAX_THREADS" ] && THREADS="$THREADS $MAX_THREADS"

make -s all >/dev/null || exit 1

echo "program,N,threads,run,primes,expected,correct,time_s" > "$RAW"
bad=0

run() {
    prog=$1 n=$2 t=$3 r=$4
    if [ "$prog" = sieve_omp ]; then
        out=$(OMP_NUM_THREADS=$t ./bin/$prog "$n" "$t")
    else
        out=$(OMP_NUM_THREADS=1 ./bin/$prog "$n")
    fi
    primes=$(echo "$out" | awk '/^primes:/ {print $2}')
    time_s=$(echo "$out" | awk '/^time_s:/ {print $2}')
    want=$(expected "$n")
    ok=yes
    if [ "$primes" != "$want" ]; then
        ok=no
        bad=1
        echo "MISMATCH  $prog N=$n threads=$t run=$r  expected=$want  got=${primes:-none}" >&2
    fi
    echo "$prog,$n,$t,$r,$primes,$want,$ok,$time_s" >> "$RAW"
    echo "run $r/$RUNS  $prog  N=$n  threads=$t  primes=$primes  time_s=$time_s  $ok" >&2
}

for r in $(seq 1 "$RUNS"); do
    for n in $NS; do
        run sieve_seq "$n" 1 "$r"
        run sieve_seg "$n" 1 "$r"
        for t in $THREADS; do
            run sieve_omp "$n" "$t" "$r"
        done
    done
done

awk -F, -v out="$OUT" -v cores="$CORES" '
NR == 1 || $7 != "yes" { next }
{
    key = $1 SUBSEP $2 SUBSEP $3
    if (!(key in best) || $8 < best[key]) best[key] = $8
    if ($1 != "sieve_omp") {
        if (!($2 in base) || $8 < base[$2]) { base[$2] = $8; baseprog[$2] = $1 }
    } else if (!(($2, $3) in seen)) {
        seen[$2, $3] = 1
        order[++rows] = $2 SUBSEP $3
    }
}
END {
    print "N,threads,min_time,speedup,efficiency" > out
    printf "\n%-12s %-9s %-8s %10s %9s %11s\n", "N", "program", "threads", "min_time", "speedup", "efficiency"
    printed = ""
    for (i = 1; i <= rows; i++) {
        split(order[i], f, SUBSEP)
        n = f[1]; t = f[2]
        if (!(n in base)) continue
        if (index(printed, " " n " ") == 0) {
            printed = printed " " n " "
            printf "%-12s %-9s %-8s %10.6f %9s %11s\n", n, "sieve_seq", 1, best["sieve_seq", n, 1], sprintf("%.2f", base[n] / best["sieve_seq", n, 1]), "-"
            printf "%-12s %-9s %-8s %10.6f %9s %11s\n", n, "sieve_seg", 1, best["sieve_seg", n, 1], sprintf("%.2f", base[n] / best["sieve_seg", n, 1]), "-"
        }
        tm = best["sieve_omp", n, t]
        s = base[n] / tm
        e = s / t
        printf "%s,%s,%.6f,%.4f,%.4f\n", n, t, tm, s, e > out
        printf "%-12s %-9s %-8s %10.6f %9.2f %11.2f%s\n", n, "sieve_omp", t, tm, s, e, (t > cores ? "  (hyper-threads)" : "")
    }
    print ""
    for (n in base) printf "baseline N=%s: %s %.6f s\n", n, baseprog[n], base[n]
}' "$RAW"

echo
echo "raw runs: $RAW   summary: $OUT"
if [ "$bad" -ne 0 ]; then
    echo "RESULT: prime count MISMATCH found (see MISMATCH lines; those runs are excluded)"
    exit 1
fi
echo "RESULT: all runs matched the known prime counts"
