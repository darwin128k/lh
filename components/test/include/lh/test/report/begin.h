/**
 * @file begin.h
 * @brief Report slot: a test starts.
 */

#ifndef LH_TEST_REPORT_BEGIN_H
#define LH_TEST_REPORT_BEGIN_H

#include <lh/core/self.h>
#include <lh/test/entry.h>

/**
 * @typedef lh_test_report_begin_fn
 * @brief Function type called before a test runs.
 *
 * @param self  Context of the report.
 * @param entry The test.
 */
typedef lh_void(lh_test_report_begin_fn)(lh_self_ptr self, const lh_test_entry_t *entry);

#endif /* LH_TEST_REPORT_BEGIN_H */
