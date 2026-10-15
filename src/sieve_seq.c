#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>
#include "timer.h"

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "usage: %s N\n", argv[0]);
        return 1;
    }
    char *end;
    uint64_t n = strtoull(argv[1], &end, 10);
    if (*end != '\0' || argv[1][0] == '-') {
        fprintf(stderr, "error: N must be a non-negative whole number\n");
        return 1;
    }

    double t0 = wall_time();

    unsigned char *is_prime = malloc(n + 1);
    if (is_prime == NULL) {
        fprintf(stderr, "error: cannot allocate %" PRIu64 " bytes\n", n + 1);
        return 1;
    }
    memset(is_prime, 1, n + 1);
    is_prime[0] = 0;
    if (n >= 1)
        is_prime[1] = 0;

    for (uint64_t p = 2; p * p <= n; p++) {
        if (!is_prime[p])
            continue;
        for (uint64_t m = p * p; m <= n; m += p)
            is_prime[m] = 0;
    }

    uint64_t count = 0;
    for (uint64_t i = 2; i <= n; i++)
        count += is_prime[i];

    free(is_prime);
    double elapsed = wall_time() - t0;

    printf("N:      %" PRIu64 "\n", n);
    printf("primes: %" PRIu64 "\n", count);
    printf("time_s: %.6f\n", elapsed);
    return 0;
}
