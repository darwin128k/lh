/**
 * @file random.h
 * @brief Numbers that look random and are the same in every run: ::lh_test_random_t.
 */

#ifndef LH_TEST_RANDOM_H
#define LH_TEST_RANDOM_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/numeric/fixed/types.h>
#include <lh/core/size.h>
#include <lh/core/void.h>

/**
 * @struct lh_test_random
 * @brief Where the sequence is (xorshift, 64 bits).
 */
struct lh_test_random
{
    /** The last number; never 0. */
    lh_u64_t state;
};

/** @copybrief lh_test_random */
typedef struct lh_test_random lh_test_random_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Start the sequence of @p seed. */
lh_void
lh_test_random_init(lh_test_random_t *self, lh_u32_t seed);

/** @brief The next 64 bits. */
lh_u64_t
lh_test_random_next(lh_test_random_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_RANDOM_H */
