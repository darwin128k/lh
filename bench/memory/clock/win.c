/**
 * @file win.c
 * @brief Windows high-resolution monotonic benchmark clock.
 */

#include "clock.h"
#include <windows.h>

double
lh_memory_bench_clock(void)
{
    LARGE_INTEGER frequency;
    LARGE_INTEGER value;
    if (!QueryPerformanceFrequency(&frequency) || !QueryPerformanceCounter(&value))
    {
        return -1.0;
    }
    return (double)value.QuadPart / (double)frequency.QuadPart;
}
