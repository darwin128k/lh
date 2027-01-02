/**
 * @file backend.h
 * @brief Uniform host benchmark callback across the selected memory kernel.
 */

#ifndef LH_MEMORY_BENCH_BACKEND_H
#define LH_MEMORY_BENCH_BACKEND_H

#include <lh/core/memory/std.h>
#include <lh/core/null.h>

enum lh_memory_bench_kind
{
    bench_copy,
    bench_move,
    bench_set,
    bench_compare,
    bench_find,
    bench_find_sequence,
    bench_rfind_sequence
};

/**
 * @typedef lh_memory_bench_copy_cb
 * @brief Measured operation over two buffers and a byte count.
 */
typedef lh_ptr (*lh_memory_bench_copy_cb)(lh_ptr, const lh_ptr, lh_usize_t);

/** @brief Obtain the original kernel entry for an identical measured case, or null. */
lh_memory_bench_copy_cb
lh_memory_bench_original(enum lh_memory_bench_kind kind);

#endif /* LH_MEMORY_BENCH_BACKEND_H */
