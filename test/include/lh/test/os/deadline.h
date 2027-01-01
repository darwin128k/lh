/**
 * @file deadline.h
 * @brief A bound on how long a test waits for another thread: `lh_test_os_deadline_*`.
 *
 * ```
 * lh_test_os_deadline_init(&end, LH_TEST_OS_DEADLINE_MS);
 * while (!lh_atomic_bool_get_acquire(&done) && lh_test_os_deadline_wait(&end))
 * {
 * }
 * lh_test_check(test, lh_atomic_bool_get_acquire(&done));
 * ```
 */

#ifndef LH_TEST_OS_DEADLINE_H
#define LH_TEST_OS_DEADLINE_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/numeric/fixed/types.h>
#include <lh/core/void.h>

/** @brief How long what comes at once is waited for before the test gives up, in milliseconds. */
#ifndef LH_TEST_OS_DEADLINE_MS
#    define LH_TEST_OS_DEADLINE_MS 5000U
#endif

/** @brief When to give up. */
struct lh_test_os_deadline
{
    /** The tick to give up at, in microseconds. */
    lh_u64_t end;
};

/** @copybrief lh_test_os_deadline */
typedef struct lh_test_os_deadline lh_test_os_deadline_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Give up @p ms milliseconds from now. */
lh_void
lh_test_os_deadline_init(lh_test_os_deadline_t *self, lh_u32_t ms);

/** @brief Whether the time is over. */
lh_bool_t
lh_test_os_deadline_is_over(const lh_test_os_deadline_t *self);

/** @brief Sleep a millisecond; ::lh_bool_false, without a sleep, when the time is over. */
lh_bool_t
lh_test_os_deadline_wait(const lh_test_os_deadline_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_OS_DEADLINE_H */
