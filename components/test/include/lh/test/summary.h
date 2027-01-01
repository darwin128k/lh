/**
 * @file summary.h
 * @brief How many tests of a run ended which way: ::lh_test_summary_t.
 */

#ifndef LH_TEST_SUMMARY_H
#define LH_TEST_SUMMARY_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/size.h>
#include <lh/core/void.h>
#include <lh/test/outcome.h>

/**
 * @struct lh_test_summary
 * @brief Three counters.
 */
struct lh_test_summary
{
    /** Tests whose checks all held. */
    lh_usize_t passed;
    /** Tests with a check that did not hold. */
    lh_usize_t failed;
    /** Tests that could not run here. */
    lh_usize_t skipped;
};

/** @copybrief lh_test_summary */
typedef struct lh_test_summary lh_test_summary_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Start @p self at zero. */
lh_void
lh_test_summary_init(lh_test_summary_t *self);

/** @brief Count one test that ended with @p outcome. */
lh_void
lh_test_summary_add(lh_test_summary_t *self, lh_test_outcome_t outcome);

/** @brief Tests that passed. */
lh_usize_t
lh_test_summary_get_passed(const lh_test_summary_t *self);

/** @brief Tests that failed. */
lh_usize_t
lh_test_summary_get_failed(const lh_test_summary_t *self);

/** @brief Tests that were skipped. */
lh_usize_t
lh_test_summary_get_skipped(const lh_test_summary_t *self);

/**
 * @brief Whether the run proves something: no test failed, and at least one was chosen.
 *
 * A run that chose nothing is no success: a misspelled name must not look like a passed
 * test.
 */
lh_bool_t
lh_test_summary_is_success(const lh_test_summary_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_SUMMARY_H */
