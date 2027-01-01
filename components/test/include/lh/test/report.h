/**
 * @file report.h
 * @brief The contract for showing a run: ::lh_test_report_t.
 *
 * The run decides what passed; a report only tells it to somebody: as text
 * (`lh/test/report/text.h`), to a display of a board, to a test's own record. Every slot is
 * optional, and a ::lh_null slot says nothing. The report cannot change a result.
 */

#ifndef LH_TEST_REPORT_H
#define LH_TEST_REPORT_H

#include <lh/core/ptr.h>
#include <lh/test/report/begin.h>
#include <lh/test/report/end.h>
#include <lh/test/report/fail.h>
#include <lh/test/report/finish.h>
#include <lh/test/report/skip.h>

/**
 * @struct lh_test_report
 * @brief Five calls and the context they get.
 */
struct lh_test_report
{
    /** A test starts, or ::lh_null. */
    lh_test_report_begin_fn *begin;
    /** A check did not hold, or ::lh_null. */
    lh_test_report_fail_fn *fail;
    /** A test is skipped, or ::lh_null. */
    lh_test_report_skip_fn *skip;
    /** A test ended, or ::lh_null. */
    lh_test_report_end_fn *end;
    /** The run is over, or ::lh_null. */
    lh_test_report_finish_fn *finish;
    /** Caller-owned, passed to every call. */
    lh_ptr context;
};

/** @copybrief lh_test_report */
typedef struct lh_test_report lh_test_report_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Fill every field of @p self; any slot may be ::lh_null. */
lh_void
lh_test_report_init(lh_test_report_t *self, lh_test_report_begin_fn *begin,
                    lh_test_report_fail_fn *fail, lh_test_report_skip_fn *skip,
                    lh_test_report_end_fn *end, lh_test_report_finish_fn *finish, lh_ptr context);

/** @brief Tell that @p entry starts, if @p self listens. */
lh_void
lh_test_report_begin(const lh_test_report_t *self, const lh_test_entry_t *entry);

/** @brief Tell that @p failure happened in @p entry, if @p self listens. */
lh_void
lh_test_report_fail(const lh_test_report_t *self, const lh_test_entry_t *entry,
                    const lh_test_failure_t *failure);

/** @brief Tell that @p entry is skipped for @p reason, if @p self listens. */
lh_void
lh_test_report_skip(const lh_test_report_t *self, const lh_test_entry_t *entry, lh_str_cptr reason);

/** @brief Tell that @p entry ended with @p outcome, if @p self listens. */
lh_void
lh_test_report_end(const lh_test_report_t *self, const lh_test_entry_t *entry,
                   lh_test_outcome_t outcome);

/** @brief Tell that the run is over, if @p self listens. */
lh_void
lh_test_report_finish(const lh_test_report_t *self, const lh_test_summary_t *summary);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_REPORT_H */
