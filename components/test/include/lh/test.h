/**
 * @file test.h
 * @brief One running test: ::lh_test_t.
 *
 * `lh/test/run.h` makes one for every test it runs and gives it to the test function. The
 * function makes its checks through the macros of `lh/test/check.h`, which call the
 * functions here. A check that does not hold is counted and told to the report at once;
 * the test goes on unless the macro says otherwise.
 *
 * One thread: checks made by several threads at a time need a lock of the host.
 */

#ifndef LH_TEST_H
#define LH_TEST_H

#include <lh/test/relation.h>
#include <lh/test/report.h>

/**
 * @def LH_TEST_PLACES_MAX
 * @brief How many places inside each other a test can name; a deeper one is not shown.
 */
#define LH_TEST_PLACES_MAX 4U

/**
 * @struct lh_test
 * @brief The state of a test between its start and its end.
 */
struct lh_test
{
    /** The test that runs. */
    const lh_test_entry_t *entry;
    /** Where failures are told. */
    const lh_test_report_t *report;
    /** Checks that did not hold. */
    lh_usize_t failures;
    /** Whether the test said that it cannot run here. */
    lh_bool_t skipped;
    /** Where the test is, the outermost place first. */
    lh_test_place_t places[LH_TEST_PLACES_MAX];
    /** Number of @ref places in use. */
    lh_usize_t places_count;
};

/** @copybrief lh_test */
typedef struct lh_test lh_test_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Start @p self for @p entry; both it and @p report are borrowed. */
lh_void
lh_test_init(lh_test_t *self, const lh_test_entry_t *entry, const lh_test_report_t *report);

/** @brief The test that runs: its entry in the list. */
const lh_test_entry_t *
lh_test_get_entry(const lh_test_t *self);

/** @brief Number of checks that did not hold so far. */
lh_usize_t
lh_test_get_failures(const lh_test_t *self);

/** @brief Whether ::lh_test_skip was called. */
lh_bool_t
lh_test_is_skipped(const lh_test_t *self);

/**
 * @brief Say where the test is now: @p label is @p value, for failures that follow.
 *
 * A label that is already known gets the new value and ends the places inside it, so the
 * inner of two loops never shows a round of the outer one that is over.
 *
 * @param self  The running test.
 * @param label What is counted; borrowed until the test ends.
 * @param value Where it stands; a text or bytes are borrowed as long as the place is.
 */
lh_void
lh_test_enter(lh_test_t *self, lh_str_cptr label, lh_test_value_t value);

/** @brief Forget the places, after the loop that named them. */
lh_void
lh_test_leave(lh_test_t *self);

/** @brief Count @p failure and tell it to the report. */
lh_void
lh_test_fail(lh_test_t *self, const lh_test_failure_t *failure);

/**
 * @brief Say that the test cannot run here, for example for want of a device.
 *
 * The test has to return afterwards. A failure, before or after, still counts.
 *
 * @param self   The running test.
 * @param reason What is missing, for the report; may be ::lh_null.
 */
lh_void
lh_test_skip(lh_test_t *self, lh_str_cptr reason);

/**
 * @brief Check that @p holds is not zero.
 *
 * @param self       The running test.
 * @param holds      The condition.
 * @param file       Where the check is.
 * @param line       Line in @p file.
 * @param expression The check as it is written.
 * @return @p holds, so that a caller can stop.
 */
lh_bool_t
lh_test_check_at(lh_test_t *self, lh_bool_t holds, lh_str_cptr file, lh_uint_t line,
                 lh_str_cptr expression);

/**
 * @brief Check that @p left @p relation @p right; a failure shows both values.
 *
 * @return Whether it holds, so that a caller can stop.
 */
lh_bool_t
lh_test_compare_at(lh_test_t *self, lh_test_relation_t relation, lh_test_value_t left,
                   lh_test_value_t right, lh_str_cptr file, lh_uint_t line, lh_str_cptr expression);

/** @brief How the test ended, as far as it got: failed before skipped before passed. */
lh_test_outcome_t
lh_test_get_outcome(const lh_test_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_H */
