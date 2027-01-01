/**
 * @file lock.h
 * @brief One recursive lock for the whole program, the critical section of the runner.
 */

#ifndef LH_TEST_LOCK_H
#define LH_TEST_LOCK_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/void.h>

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Make the lock; before any thread starts. */
lh_void lh_test_lock_init(lh_void);

/** @brief Take it; the thread that has it may take it again. */
lh_void lh_test_lock_enter(lh_void);

/** @brief Give it back, as often as it was taken. */
lh_void lh_test_lock_leave(lh_void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_LOCK_H */
