/**
 * @file end.h
 * @brief Report slot: a test ended.
 */

#ifndef LH_TEST_REPORT_END_H
#define LH_TEST_REPORT_END_H

#include <lh/core/self.h>
#include <lh/test/entry.h>
#include <lh/test/outcome.h>

/**
 * @typedef lh_test_report_end_fn
 * @brief Function type called after a test returned.
 *
 * @param self    Context of the report.
 * @param entry   The test.
 * @param outcome How it ended.
 */
typedef lh_void(lh_test_report_end_fn)(lh_self_ptr self, const lh_test_entry_t *entry,
                                       lh_test_outcome_t outcome);

#endif /* LH_TEST_REPORT_END_H */
