#!/bin/bash

set -u
cd "$(dirname "$0")/.." || exit 1

RUNS=${RUNS:-5}
N=${N:-1000000000}
THREADS=${THREADS:-"1 4"}
PROGS=${PROGS:-"sieve_omp sieve_odd sieve_bit"}
SEG=${SEG:-32768}
OUT=${OUT:-results/compare_runs.csv}

export OMP_PLACES=cores OMP_PROC_BIND=close
unset OMP_SCHEDULE

case $N in
    100000000) want=5761455 ;;
    1000000000) want=50847534 ;;
    10000000000) want=455052511 ;;
    *) echo "error: no known prime count for N=$N" >&2; exit 1 ;;
esac

make -s all >/dev/null || exit 1

echo "program,N,threads,segment_bytes,run,primes,correct,time_s" > "$OUT"
bad=0
for r in $(seq 1 "$RUNS"); do
    for t in $THREADS; do
        for p in $PROGS; do
            for s in $SEG; do
                out=$(OMP_NUM_THREADS=$t ./bin/$p "$N" "$t" "$s")
                primes=$(echo "$out" | awk '/^primes:/ {print $2}')
                time_s=$(echo "$out" | awk '/^time_s:/ {print $2}')
                ok=yes
                if [ "$primes" != "$want" ]; then
                    ok=no
                    bad=1
                    echo "MISMATCH  $p N=$N threads=$t seg=$s  expected=$want  got=${primes:-none}" >&2
                fi
                echo "$p,$N,$t,$s,$r,$primes,$ok,$time_s" >> "$OUT"
                echo "run $r/$RUNS  $p  threads=$t  seg=$s  primes=$primes  time_s=$time_s  $ok" >&2
            done
        done
    done
done

awk -F, 'NR > 1 && $7 == "yes" {
    key = $1 " " $3 " " $4
    if (!(key in best)) order[++n] = key
    if (!(key in best) || $8 < best[key]) best[key] = $8
}
END {
    printf "\n%-10s %-8s %-14s %10s\n", "program", "threads", "segment_bytes", "min_time"
    for (i = 1; i <= n; i++) {
        split(order[i], f, " ")
        printf "%-10s %-8s %-14s %10.6f\n", f[1], f[2], f[3], best[order[i]]
    }
}' "$OUT"

echo
echo "raw runs: $OUT"
exit $bad
