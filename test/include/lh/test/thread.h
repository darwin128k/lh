/**
 * @file thread.h
 * @brief A second thread for a test: ::lh_test_thread_t.
 *
 * Taken from the system directly, so that the tests of the core have it in a build of LH
 * without the component os too.
 */

#ifndef LH_TEST_THREAD_H
#define LH_TEST_THREAD_H

#include <lh/core/bool.h>
#include <lh/core/byte.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/null.h>
#include <lh/core/ptr.h>

/** @brief What a thread does, with the context given at its start. */
typedef lh_void (*lh_test_thread_fn)(lh_ptr context);

/**
 * @struct lh_test_thread
 * @brief One thread between start and join; stays where it is meanwhile.
 */
struct lh_test_thread
{
    /** What it does. */
    lh_test_thread_fn run;
    /** Its context. */
    lh_ptr context;
    /** The system's name for it. */
    lh_ptr handle;
};

/** @copybrief lh_test_thread */
typedef struct lh_test_thread lh_test_thread_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Let @p run run with @p context beside the caller; ends the program when it cannot. */
lh_void
lh_test_thread_start(lh_test_thread_t *self, lh_test_thread_fn run, lh_ptr context);

/** @brief Wait for the end of it. */
lh_void
lh_test_thread_join(lh_test_thread_t *self);

/** @brief Run @p run with @p context in a thread of its own, and wait for it. */
lh_void
lh_test_thread_run(lh_test_thread_fn run, lh_ptr context);

/** @brief Let another thread run; for a loop that waits. */
lh_void lh_test_thread_yield(lh_void);

/** @brief A name of the calling thread: the same within it, another in every other one. */
lh_ptr lh_test_thread_get_id(lh_void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_THREAD_H */
