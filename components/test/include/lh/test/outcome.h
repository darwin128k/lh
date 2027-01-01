/**
 * @file outcome.h
 * @brief How one test ended: ::lh_test_outcome_t.
 */

#ifndef LH_TEST_OUTCOME_H
#define LH_TEST_OUTCOME_H

/**
 * @enum lh_test_outcome
 * @brief The three ends of a test.
 */
enum lh_test_outcome
{
    /** Every check held. */
    lh_test_outcome_passed,
    /** A check did not hold, whether the test was skipped afterwards or not. */
    lh_test_outcome_failed,
    /** The test said that it cannot run here. */
    lh_test_outcome_skipped
};

/** @copybrief lh_test_outcome */
typedef enum lh_test_outcome lh_test_outcome_t;

#endif /* LH_TEST_OUTCOME_H */
