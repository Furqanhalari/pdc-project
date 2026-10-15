#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>
#include "timer.h"

static int parse_u64(const char *s, uint64_t *out)
{
    char *end;
    *out = strtoull(s, &end, 10);
    return s[0] != '\0' && s[0] != '-' && *end == '\0';
}

int main(int argc, char *argv[])
{
    if (argc != 2 && argc != 3) {
        fprintf(stderr, "usage: %s N [segment_bytes]\n", argv[0]);
        return 1;
    }
    uint64_t n;
    if (!parse_u64(argv[1], &n)) {
        fprintf(stderr, "error: N must be a non-negative whole number\n");
        return 1;
    }
    uint64_t seg = 32768;
    if (argc == 3 && (!parse_u64(argv[2], &seg) || seg == 0)) {
        fprintf(stderr, "error: segment_bytes must be a positive whole number\n");
        return 1;
    }

    double t0 = wall_time();

    uint64_t r = 0;
    while ((r + 1) * (r + 1) <= n)
        r++;

    unsigned char *small = malloc(r + 1);
    uint64_t *primes = malloc((r + 1) * sizeof(uint64_t));
    unsigned char *block = malloc(seg);
    if (small == NULL || primes == NULL || block == NULL) {
        fprintf(stderr, "error: out of memory\n");
        return 1;
    }

    memset(small, 1, r + 1);
    uint64_t nprimes = 0;
    for (uint64_t p = 2; p <= r; p++) {
        if (!small[p])
            continue;
        primes[nprimes++] = p;
        for (uint64_t m = p * p; m <= r; m += p)
            small[m] = 0;
    }

    uint64_t count = 0;
    for (uint64_t low = 2; low <= n; low += seg) {
        uint64_t high = low + seg - 1;
        if (high > n)
            high = n;
        memset(block, 1, high - low + 1);

        for (uint64_t i = 0; i < nprimes; i++) {
            uint64_t p = primes[i];
            if (p * p > high)
                break;
            uint64_t start = (low + p - 1) / p * p;
            if (start < p * p)
                start = p * p;
            for (uint64_t m = start; m <= high; m += p)
                block[m - low] = 0;
        }

        for (uint64_t i = 0; i <= high - low; i++)
            count += block[i];
    }

    free(block);
    free(primes);
    free(small);
    double elapsed = wall_time() - t0;

    printf("N:      %" PRIu64 "\n", n);
    printf("segment_bytes: %" PRIu64 "\n", seg);
    printf("primes: %" PRIu64 "\n", count);
    printf("time_s: %.6f\n", elapsed);
    return 0;
}
