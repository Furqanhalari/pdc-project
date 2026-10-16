#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>
#include <omp.h>
#include "timer.h"

static int parse_u64(const char *s, uint64_t *out)
{
    char *end;
    *out = strtoull(s, &end, 10);
    return s[0] != '\0' && s[0] != '-' && *end == '\0';
}

int main(int argc, char *argv[])
{
    if (argc < 2 || argc > 4) {
        fprintf(stderr, "usage: %s N [threads] [segment_bytes]\n", argv[0]);
        return 1;
    }
    uint64_t n;
    if (!parse_u64(argv[1], &n)) {
        fprintf(stderr, "error: N must be a non-negative whole number\n");
        return 1;
    }
    uint64_t threads;
    if (argc >= 3) {
        if (!parse_u64(argv[2], &threads) || threads == 0) {
            fprintf(stderr, "error: threads must be a positive whole number\n");
            return 1;
        }
        omp_set_num_threads((int)threads);
    }
    threads = (uint64_t)omp_get_max_threads();
    uint64_t seg = 32768;
    if (argc == 4 && (!parse_u64(argv[3], &seg) || seg == 0)) {
        fprintf(stderr, "error: segment_bytes must be a positive whole number\n");
        return 1;
    }
    if (getenv("OMP_SCHEDULE") == NULL)
        omp_set_schedule(omp_sched_dynamic, 16);
    omp_sched_t kind;
    int chunk;
    omp_get_schedule(&kind, &chunk);
    const char *kind_names[] = {"?", "static", "dynamic", "guided", "auto"};
    int kind_id = kind & ~omp_sched_monotonic;
    const char *kind_name = kind_id >= 1 && kind_id <= 4 ? kind_names[kind_id] : "?";

    double *thread_time = calloc(threads, sizeof(double));
    if (thread_time == NULL) {
        fprintf(stderr, "error: out of memory\n");
        return 1;
    }

    double t0 = wall_time();

    uint64_t r = 0;
    while ((r + 1) * (r + 1) <= n)
        r++;

    unsigned char *small = malloc(r + 1);
    uint64_t *primes = malloc((r + 1) * sizeof(uint64_t));
    if (small == NULL || primes == NULL) {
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

    uint64_t jmax = n >= 3 ? (n - 1) / 2 : 0;
    uint64_t bits = seg * 8;
    uint64_t nseg = jmax >= 1 ? (jmax - 1) / bits + 1 : 0;
    uint64_t count = n >= 2 ? 1 : 0;
    int oom = 0;

    #pragma omp parallel
    {
        unsigned char *block = malloc(seg);
        if (block == NULL) {
            #pragma omp atomic write
            oom = 1;
        }

        int tid = omp_get_thread_num();
        double ts = wall_time();

        #pragma omp for schedule(runtime) reduction(+:count) nowait
        for (uint64_t k = 0; k < nseg; k++) {
            if (block == NULL)
                continue;
            uint64_t lowj = 1 + k * bits;
            uint64_t highj = lowj + bits - 1;
            if (highj > jmax)
                highj = jmax;
            uint64_t low = 2 * lowj + 1;
            uint64_t high = 2 * highj + 1;
            uint64_t len = highj - lowj + 1;
            memset(block, 0xFF, (len + 7) / 8);
            if (len % 8 != 0)
                block[len / 8] &= (1 << (len % 8)) - 1;

            for (uint64_t i = 1; i < nprimes; i++) {
                uint64_t p = primes[i];
                if (p * p > high)
                    break;
                uint64_t start = (low + p - 1) / p * p;
                if (start < p * p)
                    start = p * p;
                if (start % 2 == 0)
                    start += p;
                for (uint64_t j = (start - 1) / 2; j <= highj; j += p)
                    block[(j - lowj) / 8] &= ~(1 << ((j - lowj) % 8));
            }

            for (uint64_t i = 0; i < (len + 7) / 8; i++)
                count += __builtin_popcount(block[i]);
        }

        thread_time[tid] = wall_time() - ts;
        free(block);
    }

    free(primes);
    free(small);
    double elapsed = wall_time() - t0;

    if (oom) {
        fprintf(stderr, "error: out of memory\n");
        return 1;
    }

    printf("N:      %" PRIu64 "\n", n);
    printf("threads: %" PRIu64 "\n", threads);
    printf("segment_bytes: %" PRIu64 "\n", seg);
    printf("schedule: %s,%d\n", kind_name, chunk);
    printf("primes: %" PRIu64 "\n", count);
    printf("time_s: %.6f\n", elapsed);
    double tmin = thread_time[0], tmax = thread_time[0];
    for (uint64_t t = 0; t < threads; t++) {
        printf("thread_time_s: %" PRIu64 " %.6f\n", t, thread_time[t]);
        if (thread_time[t] < tmin)
            tmin = thread_time[t];
        if (thread_time[t] > tmax)
            tmax = thread_time[t];
    }
    printf("thread_gap_s: %.6f\n", tmax - tmin);
    free(thread_time);
    return 0;
}
