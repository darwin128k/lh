/**
 * @file clock.h
 * @brief Monotonic host clock for the standalone memory benchmark.
 */

#ifndef LH_MEMORY_BENCH_CLOCK_H
#define LH_MEMORY_BENCH_CLOCK_H

/**
 * @brief Read monotonically increasing seconds.
 * @return Seconds or a negative value on failure.
 */
double
lh_memory_bench_clock(void);

#endif /* LH_MEMORY_BENCH_CLOCK_H */
