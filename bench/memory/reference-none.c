/**
 * @file reference-none.c
 * @brief Benchmark composition without an original comparison object.
 */

#include "backend.h"

lh_memory_bench_copy_cb
lh_memory_bench_original(enum lh_memory_bench_kind kind)
{
    (void)kind;
    return lh_null;
}
