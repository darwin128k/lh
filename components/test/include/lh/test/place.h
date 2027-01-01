/**
 * @file place.h
 * @brief Where a test is when a check fails: ::lh_test_place_t, such as `i = 57`.
 *
 * A check in a loop has the same file and line in every round. The test names the round
 * before its checks (::lh_test_at) and a failure shows it. Nothing is formatted until then.
 */

#ifndef LH_TEST_PLACE_H
#define LH_TEST_PLACE_H

#include <lh/test/value.h>

/**
 * @struct lh_test_place
 * @brief What is counted, and where it stands. Both are borrowed.
 */
struct lh_test_place
{
    /** What is counted, for a reader. */
    lh_str_cptr label;
    /** Where it stands. */
    lh_test_value_t value;
};

/** @copybrief lh_test_place */
typedef struct lh_test_place lh_test_place_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Fill @p self. */
lh_void
lh_test_place_init(lh_test_place_t *self, lh_str_cptr label, lh_test_value_t value);

/** @brief What is counted. */
lh_str_cptr
lh_test_place_get_label(const lh_test_place_t *self);

/** @brief Where it stands. */
const lh_test_value_t *
lh_test_place_get_value(const lh_test_place_t *self);

/** @brief Whether @p self counts @p label, by its characters. */
lh_bool_t
lh_test_place_has_label(const lh_test_place_t *self, lh_str_cptr label);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_PLACE_H */
