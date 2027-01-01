/**
 * @file finish.h
 * @brief Report slot: the run is over.
 */

#ifndef LH_TEST_REPORT_FINISH_H
#define LH_TEST_REPORT_FINISH_H

#include <lh/core/self.h>
#include <lh/test/summary.h>

/**
 * @typedef lh_test_report_finish_fn
 * @brief Function type called once, after the last test.
 *
 * @param self    Context of the report.
 * @param summary The counts of the run.
 */
typedef lh_void(lh_test_report_finish_fn)(lh_self_ptr self, const lh_test_summary_t *summary);

#endif /* LH_TEST_REPORT_FINISH_H */
