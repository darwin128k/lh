/**
 * @file run.h
 * @brief Run the tests of a list.
 */

#ifndef LH_TEST_RUN_H
#define LH_TEST_RUN_H

#include <lh/test/list.h>
#include <lh/test/outcome.h>
#include <lh/test/report.h>
#include <lh/test/summary.h>

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Run the one test @p entry, tell @p report about it, and say how it ended. */
lh_test_outcome_t
lh_test_run_one(const lh_test_entry_t *entry, const lh_test_report_t *report);

/**
 * @brief Run every test of a list that @p pattern chooses, in the order of the list.
 *
 * @param entries The list; may be ::lh_null when @p count is 0.
 * @param count   Number of entries.
 * @param pattern Full name or pattern (::lh_test_filter_matches); ::lh_null for all tests.
 * @param report  Who is told.
 * @return The counts; ::lh_test_summary_is_success is the result of the run.
 */
lh_test_summary_t
lh_test_run(const lh_test_entry_t *entries, lh_usize_t count, lh_str_cptr pattern,
            const lh_test_report_t *report);

/**
 * @brief ::lh_test_run over @p count lists, one after the other, with one report.
 */
lh_test_summary_t
lh_test_run_lists(const lh_test_list_t *const *lists, lh_usize_t count, lh_str_cptr pattern,
                  const lh_test_report_t *report);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_RUN_H */
