/**
 * @file posix.c
 * @brief POSIX monotonic benchmark clock.
 */

#define _POSIX_C_SOURCE 200809L
#include "clock.h"
#include <time.h>

double
lh_memory_bench_clock(void)
{
    struct timespec value;
    if (clock_gettime(CLOCK_MONOTONIC, &value) != 0)
    {
        return -1.0;
    }
    return (double)value.tv_sec + (double)value.tv_nsec * 1.0e-9;
}
