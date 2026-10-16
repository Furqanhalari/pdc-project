# Performance analysis: parallel segmented sieve (OpenMP)

Machine: Intel Core i7-1165G7, 4 physical cores, WSL2. Threads pinned one per physical core
(`OMP_PLACES=cores OMP_PROC_BIND=close`), schedule `dynamic,16`, 32 KiB segments.
Data: `results/benchmark.csv` (minimum of 5 interleaved runs, every prime count checked against pi(N)).
Plots: `python3 scripts/plot.py` writes `results/speedup.png`, `efficiency.png`, `time.png`, `amdahl.png`.

Speedup is measured against the **best serial program** (`sieve_seg`), not against our own 1-thread run.

## 1. The measurements

| N | Threads | Min time (s) | Speedup | Efficiency |
|---|---|---|---|---|
| 10^8 | 1 | 0.0883 | 1.00 | 1.00 |
| 10^8 | 2 | 0.0468 | 1.89 | 0.95 |
| 10^8 | 4 | 0.0294 | 3.01 | 0.75 |
| 10^9 | 1 | 1.1590 | 0.99 | 0.99 |
| 10^9 | 2 | 0.6587 | 1.74 | 0.87 |
| 10^9 | 4 | 0.3755 | 3.05 | 0.76 |

![speedup](../results/speedup.png)
![efficiency](../results/efficiency.png)
![time](../results/time.png)

## 2. Strong scalability

Strong scaling = keep N fixed, add threads, see how the time falls.

- Time does fall every time we add cores: at 10^9 it goes 1.16 s -> 0.66 s -> 0.38 s.
- But each doubling gives less than 2x: about 1.75x per doubling at 10^9; at 10^8 1.89x (1 -> 2), then 1.59x (2 -> 4).
- With 4 cores we get about **3x**, not 4x. The curve bends away from the ideal line.
- A bigger problem does **not** scale better: 10^8 and 10^9 both end at about 3.0x on 4 threads.
  This is a useful clue (see section 4): the usual suspects, serial code and thread start-up,
  are fixed costs that should matter *less* at 10^9 than at 10^8. They turn out to matter very little.

## 3. Amdahl's Law fit

Amdahl's Law: if a fraction f of the work is serial, then `S(p) = 1 / (f + (1 - f) / p)`.
We picked the f that fits our measured speedups best (least squares on `1/S`, which is a straight line in f:
`1/S - 1/p = f * (1 - 1/p)`, so `f = sum(x*y) / sum(x*x)` with `x = 1 - 1/p`, `y = 1/S - 1/p`).

| N | Fitted f | Amdahl S(2) | Measured S(2) | Amdahl S(4) | Measured S(4) | Max speedup 1/f |
|---|---|---|---|---|---|---|
| 10^8 | 0.094 | 1.83 | 1.89 | 3.12 | 3.01 | 10.7 |
| 10^9 | 0.118 | 1.79 | 1.74 | 2.96 | 3.05 | 8.5 |

![amdahl](../results/amdahl.png)

The curve fits the two points within about 3%. That sounds good, but the fit uses only two points
and one free parameter, so it is not strong evidence. Two more warnings:

- **The f values do not agree with each other.** Solving for f at each thread count separately gives
  10^8: f = 0.058 (2 threads) and 0.110 (4 threads), so f *grows* with threads; 10^9: f = 0.149 and 0.104,
  so f *shrinks*. A real serial fraction is a fixed property of the program and should be the same every time.
- **Our real serial part is much smaller than f.** We timed the serial step on its own: sieving the base
  primes up to sqrt(N) (and the malloc/free around it) takes **0.016 ms** at 10^8 (1,229 base primes) and
  **0.066 ms** at 10^9 (3,401 base primes). That is about 0.02% and 0.006% of the run. With the real f = 0.00006,
  Amdahl predicts S(4) = 3.999, practically the ideal line.

So the fitted f of about 0.1 is **not** a serial fraction. It is a single number that summarises "everything
that made us lose 25%". Amdahl's Law is the wrong model for what is happening here, and the 1/f limit of 8.5 to 10.7
should not be read as a real prediction for more cores.

## 4. Where speedup flattens, and why

We checked the three usual explanations one at a time, with extra measurements (10^9, pinned, 5 runs each).

### 4.1 Serial base-prime step: ruled out
Measured above: 0.066 ms out of about 1,150 ms. It cannot cost 25% of the speedup.
Amdahl's Law is still correct, there is just almost nothing serial left in this program to limit it.

### 4.2 OpenMP overhead and load imbalance: ruled out (at 10^9)
`sieve_omp` prints how long each thread spent in the loop.
- Gap between the slowest and fastest thread: **under 0.5 ms** (dynamic schedule balances well).
- Wall time minus the slowest thread's loop time (thread start-up, base primes, reduction, free): **under 1 ms**.
Together that is under 0.5% of 360 ms. At 10^8 (about 28 ms total) the same fixed costs are up to about 4%,
so at the small size they explain a little of the loss, but not most of it.

### 4.3 Each core simply runs slower when all four are busy: this is the main cause
Add up the time every thread spent working ("thread-seconds"). If parallelism were free, this total
would stay the same as the 1-thread time. It doesn't:

| N | Threads | Total thread-seconds (min of 5) | vs 1 thread |
|---|---|---|---|
| 10^9 | 1 | 1.120 | 1.00 |
| 10^9 | 2 | 1.221 | 1.09 |
| 10^9 | 4 | 1.423 | 1.27 |
| 10^8 | 1 | 0.0857 | 1.00 |
| 10^8 | 2 | 0.0861 | 1.00 |
| 10^8 | 4 | 0.1058 | 1.23 |

The threads do the same total work (the same segments) but each one takes about 25% longer when 4 run at once.
1 / 1.27 = 0.79, which is close to the 4-thread efficiency we measured (0.76). So nearly all of the lost
efficiency is here, not in serial code or overhead.

To check that OpenMP itself is not the cause, we ran **independent copies of the serial `sieve_seg`**
(no OpenMP, no shared data at all) at the same time, each pinned to its own physical core with `taskset`:

| Copies running at once | Time of each copy, 10^9 (s), 3 rounds |
|---|---|
| 1 | 1.19 to 1.30 |
| 2 | 1.26 to 1.36 |
| 4 | 1.45 to 1.51 |

Same picture: **4 busy cores make every core about 22% slower**, even for completely separate programs.
So the limit is the hardware when it is fully loaded, not our parallel code.

Which part of the hardware? We could not measure this directly (WSL2 gives no access to clock speed or
cache/memory counters), so this is our best reading, not a proven fact:
- **Clock speed (turbo), most likely.** This laptop chip runs one busy core faster than four busy cores
  (Intel's published single-core turbo is 4.7 GHz; the all-core turbo is lower), and a laptop chip with a
  12 to 28 W power limit also throttles under heat and power limits. A clock drop of roughly 15 to 20% would explain most of what we see.
- **Memory bandwidth, unlikely.** The segmented sieve was designed so that each thread works on a 32 KiB block
  that stays in its own L1 cache, and the base-prime list is only about 27 KB. Very little goes out to RAM.
  We did not measure bandwidth, so we cannot rule it out completely, but the design points away from it.
- **Shared L3 cache / WSL2 background work.** Possible small contributions; not measured.

## 5. What efficiency tells us

Efficiency `E = S / p` is "how much of each core we actually used".
- 1 thread: about 1.00. Wrapping the sieve in OpenMP costs nothing measurable.
- 2 threads: 0.95 (10^8) and 0.87 (10^9).
- 4 threads: about 0.75 for both sizes, so each core delivers about three quarters of what it does alone.
- Efficiency falls as we add cores, which is normal. Here it falls because of the per-core slowdown
  (section 4.3), not because of serial code or imbalance. That means a better algorithm would not
  fix it: an odd-only sieve or better scheduling makes every thread faster but would not change the
  "4 busy cores are each slower" effect.

## 6. Odd results, honestly

1. **2 threads at 10^9: efficiency 0.87, lower than 0.95 at 10^8.** In the benchmark all five 2-thread runs
   at 10^9 were slow (0.659 to 0.716 s). When we re-ran it for this analysis, 2 threads took 0.611 to 0.634 s,
   which would be a speedup of about 1.88 and efficiency 0.94, the same as 10^8. We cannot explain why the
   benchmark run was slower; it was not reproduced. Treat the 0.87 as noise from that session.
2. **1 thread at 10^9: speedup 0.99, slightly below 1.** `sieve_omp` on 1 thread was 1.2% slower than `sieve_seg`.
   That is smaller than the run-to-run spread (about 2%), so we cannot say whether it is real.
3. **Day-to-day variation is about 7%.** The 4-thread 10^9 minimum was 0.349 s in Session 5b, 0.376 s in the
   benchmark and 0.357 s in this session's re-run. Any difference smaller than about 7% between different
   days should not be over-interpreted. The main conclusions above (about 3x on 4 cores, real serial part
   about 0.01%, per-core slowdown about 22 to 27%) are much larger than this noise.
4. **The Amdahl fit looks good but is misleading** (section 3): the fitted f is about 1,500 to 2,000 times bigger
   than the real serial part.

## 7. Summary in one paragraph

On 4 physical cores the parallel segmented sieve is about 3x faster than the best serial program, at both
10^8 and 10^9 (efficiency about 0.75). The speedup bends away from the ideal line, and an Amdahl fit says
"f is about 0.1". But the real serial part (sieving base primes up to sqrt N) is only about 0.01% of the time, and
OpenMP overhead plus load imbalance are under 1% at 10^9. The loss comes from each core running about 25% slower when all four
are busy, which we also see with four completely independent serial programs. The most likely reason is
the lower clock speed of a laptop CPU with all cores loaded; we could not measure that directly in WSL2.
