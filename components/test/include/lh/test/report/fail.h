/**
 * @file fail.h
 * @brief Report slot: a check did not hold.
 */

#ifndef LH_TEST_REPORT_FAIL_H
#define LH_TEST_REPORT_FAIL_H

#include <lh/core/self.h>
#include <lh/test/entry.h>
#include <lh/test/failure.h>

/**
 * @typedef lh_test_report_fail_fn
 * @brief Function type called for every check that does not hold, while the test runs.
 *
 * @param self    Context of the report.
 * @param entry   The running test.
 * @param failure The check; valid only during the call.
 */
typedef lh_void(lh_test_report_fail_fn)(lh_self_ptr self, const lh_test_entry_t *entry,
                                        const lh_test_failure_t *failure);

#endif /* LH_TEST_REPORT_FAIL_H */
