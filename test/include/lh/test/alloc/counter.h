/**
 * @file counter.h
 * @brief Counts what is taken from the heap: ::lh_test_alloc_counter_t.
 */

#ifndef LH_TEST_ALLOC_COUNTER_C_H
#define LH_TEST_ALLOC_COUNTER_C_H

#include <lh/core/memory/allocator.h>

/**
 * @struct lh_test_alloc_counter
 * @brief Stands in for the runtime allocator between init and deinit.
 */
struct lh_test_alloc_counter
{
    /** The allocator that was there, put back at the end. */
    lh_memory_allocator_t saved;
    /** Blocks taken so far. */
    lh_usize_t count;
};

/** @copybrief lh_test_alloc_counter */
typedef struct lh_test_alloc_counter lh_test_alloc_counter_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Count from now on; one counter at a time. */
lh_void
lh_test_alloc_counter_init(lh_test_alloc_counter_t *self);

/** @brief Put the allocator back. */
lh_void
lh_test_alloc_counter_deinit(lh_test_alloc_counter_t *self);

/** @brief Number of blocks taken since ::lh_test_alloc_counter_init. */
lh_usize_t
lh_test_alloc_counter_get_count(const lh_test_alloc_counter_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_ALLOC_COUNTER_C_H */
