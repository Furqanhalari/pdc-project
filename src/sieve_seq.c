/*
 * sieve_seq.c - sequential Sieve of Eratosthenes (Session 1 baseline).
 *
 * Counts the primes <= N. This is the reference program: every later
 * (parallel) version must give exactly the same count, and its time is T1
 * in the speedup formula S(p) = T1 / Tp.
 *
 * Usage:   ./bin/sieve_seq N        e.g.  ./bin/sieve_seq 100000000
 *
 * The algorithm in one sentence:
 *   Start by assuming every number 2..N is prime; then for each prime p,
 *   cross out its multiples, because a multiple of p (other than p) cannot
 *   be prime. Whatever is never crossed out is prime.
 *
 * Memory: one byte per number, so N = 10^9 needs about 1 GB.
 * (N = 10^10 would need 10 GB, more than this machine has -> segmented
 * sieve in Session 4.)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>   /* PRIu64: the printf format for uint64_t */
#include "timer.h"

int main(int argc, char *argv[])
{
    /* ---- 1. Read N from the command line (not timed: this is I/O). ---- */
    if (argc != 2) {
        fprintf(stderr, "usage: %s N\n", argv[0]);
        return 1;
    }
    char *end;
    uint64_t n = strtoull(argv[1], &end, 10);   /* text -> 64-bit number */
    if (*end != '\0' || argv[1][0] == '-') {    /* reject "12abc" and "-5" */
        fprintf(stderr, "error: N must be a non-negative whole number\n");
        return 1;
    }

    /* ---- 2. Timed region: allocate, sieve, count. No printing in here. ---- */
    double t0 = wall_time();

    /*
     * is_prime[i] is 1 if i is (still believed to be) prime, 0 if crossed out.
     * We need indices 0..n, i.e. n + 1 bytes. unsigned char = 1 byte per number.
     */
    unsigned char *is_prime = malloc(n + 1);
    if (is_prime == NULL) {
        fprintf(stderr, "error: cannot allocate %" PRIu64 " bytes\n", n + 1);
        return 1;
    }
    memset(is_prime, 1, n + 1);   /* assume every number is prime ...      */
    is_prime[0] = 0;              /* ... except 0 and 1, which by definition */
    if (n >= 1)                   /*     are not prime.                       */
        is_prime[1] = 0;

    /*
     * Outer loop: only p with p * p <= n.
     *
     * Why stop at sqrt(n)?
     *   Every composite number c <= n can be written c = a * b with a <= b.
     *   Then a * a <= a * b = c <= n, so a <= sqrt(n). So every composite
     *   has a prime factor <= sqrt(n), and will already have been crossed out
     *   by that factor. Any p > sqrt(n) has nothing new left to cross out.
     *
     * We write the test as p * p <= n (not p <= sqrt(n)) to avoid floating
     * point rounding. p * p cannot overflow: p is at most about 10^5 for
     * n = 10^10, so p * p is about 10^10, far below the uint64_t limit (~1.8 * 10^19).
     */
    for (uint64_t p = 2; p * p <= n; p++) {
        if (!is_prime[p])
            continue;   /* p is composite: its multiples were already crossed out
                           by p's own prime factors, so skip it. */
        /*
         * Cross out the multiples of p, starting at p * p.
         *
         * Why start at p * p and not 2 * p?
         *   The smaller multiples 2p, 3p, ..., (p-1)p each have a factor k < p.
         *   k (or a prime factor of k) is a prime smaller than p, and its loop
         *   ran earlier and already crossed these numbers out. So p * p is the
         *   first multiple of p that might still be marked prime.
         *
         * Step by p: p*p, p*p + p, p*p + 2p, ... are exactly the multiples of p.
         */
        for (uint64_t m = p * p; m <= n; m += p)
            is_prime[m] = 0;
    }

    /* Count the survivors: these are exactly the primes <= n. */
    uint64_t count = 0;
    for (uint64_t i = 2; i <= n; i++)
        count += is_prime[i];     /* adds 1 for a prime, 0 for a composite */

    free(is_prime);
    double elapsed = wall_time() - t0;
    /* ---- end of timed region ---- */

    /* ---- 3. Report (not timed). Format is parsed by tests/test_seq.sh. ---- */
    printf("N:      %" PRIu64 "\n", n);
    printf("primes: %" PRIu64 "\n", count);
    printf("time_s: %.6f\n", elapsed);
    return 0;
}
