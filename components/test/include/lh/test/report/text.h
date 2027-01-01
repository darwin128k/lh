/**
 * @file text.h
 * @brief A report as lines of text through a ::lh_io_writer_t.
 *
 * Passed tests are silent, unless the names of all tests are wanted as they start. A run looks like
 * this:
 *
 * @code
 * date.c:41: date.a_leap_year_has_366_days: days == 366
 *     left:  365
 *     right: 366
 *     note:  the year is 2024
 * FAILED  date.a_leap_year_has_366_days
 * SKIPPED date.reads_the_clock: no clock here
 * 12 passed, 1 failed, 1 skipped
 * @endcode
 *
 * A failed write is ignored: there is nowhere left to tell about it, and the exit code of
 * the program still says the result.
 */

#ifndef LH_TEST_REPORT_TEXT_H
#define LH_TEST_REPORT_TEXT_H

#include <lh/test/report.h>

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Write the full name of @p entry. */
lh_void
lh_test_report_text_put_entry(lh_io_writer_t *writer, const lh_test_entry_t *entry);

/**
 * @brief ::lh_test_report_begin_fn; @p self is a ::lh_io_writer_t.
 *
 * Not set by ::lh_test_report_text_init. A program that dies in a test leaves its name as
 * the last line.
 */
lh_void
lh_test_report_text_begin(lh_self_ptr self, const lh_test_entry_t *entry);

/** @brief ::lh_test_report_fail_fn; @p self is a ::lh_io_writer_t. */
lh_void
lh_test_report_text_fail(lh_self_ptr self, const lh_test_entry_t *entry,
                         const lh_test_failure_t *failure);

/** @brief ::lh_test_report_skip_fn; @p self is a ::lh_io_writer_t. */
lh_void
lh_test_report_text_skip(lh_self_ptr self, const lh_test_entry_t *entry, lh_str_cptr reason);

/** @brief ::lh_test_report_end_fn; @p self is a ::lh_io_writer_t. */
lh_void
lh_test_report_text_end(lh_self_ptr self, const lh_test_entry_t *entry, lh_test_outcome_t outcome);

/** @brief ::lh_test_report_finish_fn; @p self is a ::lh_io_writer_t. */
lh_void
lh_test_report_text_finish(lh_self_ptr self, const lh_test_summary_t *summary);

/**
 * @brief Make @p self write to @p writer, which stays with the caller and outlives it.
 *
 * @param self   Report to initialize.
 * @param writer Where the lines go.
 * @param traced Whether the name of every test is written when it starts.
 */
lh_void
lh_test_report_text_init(lh_test_report_t *self, lh_io_writer_t *writer, lh_bool_t traced);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_REPORT_TEXT_H */
