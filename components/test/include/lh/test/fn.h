/**
 * @file fn.h
 * @brief The function of one test.
 */

#ifndef LH_TEST_FN_H
#define LH_TEST_FN_H

#include <lh/core/void.h>

struct lh_test;

/**
 * @typedef lh_test_fn
 * @brief Function type `lh_void(struct lh_test *)` of one test.
 *
 * It makes its checks through @p self (`lh/test/check.h`) and returns. Tests share nothing:
 * any of them may run alone.
 *
 * @param self The running test; valid until the function returns.
 */
typedef lh_void(lh_test_fn)(struct lh_test *self);

#endif /* LH_TEST_FN_H */
