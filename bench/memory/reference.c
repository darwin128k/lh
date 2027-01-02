/**
 * @file reference.c
 * @brief Benchmark adapters for an exact, separately compiled original kernel.
 */

#include "backend.h"

extern lh_ptr
lh_memory_bench_original_copy(lh_ptr, const lh_ptr, lh_usize_t);
extern lh_ptr
lh_memory_bench_original_move(lh_ptr, const lh_ptr, lh_usize_t);
extern lh_ptr lh_memory_bench_original_set(lh_ptr, lh_byte_t, lh_usize_t);
extern const lh_ptr
lh_memory_bench_original_compare(const lh_ptr, const lh_ptr, lh_usize_t);
extern const lh_ptr
lh_memory_bench_original_find(const lh_ptr, lh_usize_t, const lh_ptr, lh_usize_t);
extern const lh_ptr
lh_memory_bench_original_rfind(const lh_ptr, lh_usize_t, const lh_ptr, lh_usize_t);

static const lh_byte_t original_needle[] = {0xA5, 0xA5, 0xA5, 0xA5};

/** @brief Original overlap move with the same one-byte shift as the selected entry. */
lh_ptr
lh_memory_bench_original_move_case(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    (void)src;
    return lh_memory_bench_original_move((lh_byte_t *)dst + 1U, dst, n);
}

/** @brief Original fill with the same fixed byte as the selected entry. */
lh_ptr
lh_memory_bench_original_set_case(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    (void)src;
    return lh_memory_bench_original_set(dst, 0xA5, n);
}

/** @brief Original equal span comparison. */
lh_ptr
lh_memory_bench_original_compare_case(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    return (lh_ptr)lh_memory_bench_original_compare(dst, src, n);
}

/** @brief Original single-byte search. */
lh_ptr
lh_memory_bench_original_find_case(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    (void)dst;
    return (lh_ptr)lh_memory_bench_original_find(src, n, original_needle, 1U);
}

/** @brief Original four-byte sequence search. */
lh_ptr
lh_memory_bench_original_find_sequence_case(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    (void)dst;
    return (lh_ptr)lh_memory_bench_original_find(src, n, original_needle, sizeof(original_needle));
}

/** @brief Original four-byte reverse sequence search. */
lh_ptr
lh_memory_bench_original_rfind_sequence_case(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    (void)dst;
    return (lh_ptr)lh_memory_bench_original_rfind(src, n, original_needle, sizeof(original_needle));
}

lh_memory_bench_copy_cb
lh_memory_bench_original(enum lh_memory_bench_kind kind)
{
    switch (kind)
    {
    case bench_copy:
        return lh_memory_bench_original_copy;
    case bench_move:
        return lh_memory_bench_original_move_case;
    case bench_set:
        return lh_memory_bench_original_set_case;
    case bench_compare:
        return lh_memory_bench_original_compare_case;
    case bench_find:
        return lh_memory_bench_original_find_case;
    case bench_find_sequence:
        return lh_memory_bench_original_find_sequence_case;
    case bench_rfind_sequence:
        return lh_memory_bench_original_rfind_sequence_case;
    }
    return lh_null;
}
