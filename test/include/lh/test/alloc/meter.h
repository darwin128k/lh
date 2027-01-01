/**
 * @file meter.h
 * @brief A measured supply of memory in place of the runtime allocator: `lh_test_alloc_meter_*`.
 *
 * While it is in place the blocks come from malloc, are counted, and run out when the
 * test says so. A block taken during that time and given back later still counts, as long
 * as its owner remembers the allocator. It is for one thread at a time.
 */

#ifndef LH_TEST_ALLOC_METER_H
#define LH_TEST_ALLOC_METER_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/memory/allocator.h>
#include <lh/core/size.h>

/** @brief What was taken, what was given back and what is left. */
struct lh_test_alloc_meter
{
    /** The allocator that was there before. */
    lh_memory_allocator_t saved;
    /** Number of blocks it still gives; no end at first. */
    lh_usize_t left;
    /** Number of blocks taken. */
    lh_usize_t taken;
    /** Number of blocks given back. */
    lh_usize_t returned;
};

/** @copybrief lh_test_alloc_meter */
typedef struct lh_test_alloc_meter lh_test_alloc_meter_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Put @p self in the place of the runtime allocator. */
lh_void
lh_test_alloc_meter_init(lh_test_alloc_meter_t *self);

/** @brief Put the runtime allocator back; the counts stay. */
lh_void
lh_test_alloc_meter_deinit(lh_test_alloc_meter_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_ALLOC_METER_H */
