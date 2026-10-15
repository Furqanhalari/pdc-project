/*
 * timer.h - tiny wall-clock timer used by every program in this project.
 *
 * Why wall-clock (omp_get_wtime) and not clock()?
 *   clock() measures CPU time summed over ALL threads. With 4 threads busy for
 *   1 second, clock() reports ~4 seconds, so a parallel program would look
 *   slower. Speedup must be measured in real elapsed ("wall") time, which is
 *   what omp_get_wtime() returns.
 *
 * Usage:
 *   double t0 = wall_time();
 *   ... work to measure (no printing / file I/O in here) ...
 *   double elapsed = wall_time() - t0;   // seconds
 */
#ifndef TIMER_H
#define TIMER_H

#include <omp.h>

/* Seconds since some fixed point in the past. Only differences are meaningful. */
static inline double wall_time(void)
{
    return omp_get_wtime();
}

#endif /* TIMER_H */
