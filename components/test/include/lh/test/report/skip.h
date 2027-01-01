/**
 * @file skip.h
 * @brief Report slot: a test said that it cannot run here.
 */

#ifndef LH_TEST_REPORT_SKIP_H
#define LH_TEST_REPORT_SKIP_H

#include <lh/core/self.h>
#include <lh/test/entry.h>

/**
 * @typedef lh_test_report_skip_fn
 * @brief Function type called when a test is skipped, while it still runs.
 *
 * @param self   Context of the report.
 * @param entry  The running test.
 * @param reason What is missing, or ::lh_null; valid only during the call.
 */
typedef lh_void(lh_test_report_skip_fn)(lh_self_ptr self, const lh_test_entry_t *entry,
                                        lh_str_cptr reason);

#endif /* LH_TEST_REPORT_SKIP_H */
