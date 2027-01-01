/**
 * @file relation.h
 * @brief What a check claims about two values: ::lh_test_relation_t.
 */

#ifndef LH_TEST_RELATION_H
#define LH_TEST_RELATION_H

#include <lh/test/value.h>

/**
 * @enum lh_test_relation
 * @brief The six comparisons.
 */
enum lh_test_relation
{
    /** `==` */
    lh_test_relation_eq,
    /** `!=` */
    lh_test_relation_ne,
    /** `<` */
    lh_test_relation_lt,
    /** `<=` */
    lh_test_relation_le,
    /** `>` */
    lh_test_relation_gt,
    /** `>=` */
    lh_test_relation_ge
};

/** @copybrief lh_test_relation */
typedef enum lh_test_relation lh_test_relation_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Whether @p left @p self @p right is true.
 *
 * @return ::lh_bool_false for every relation, `!=` included, when the two are not
 *         comparable (::lh_test_value_is_comparable): such a check is a mistake, and a
 *         mistake must not pass.
 */
lh_bool_t
lh_test_relation_holds(lh_test_relation_t self, const lh_test_value_t *left,
                       const lh_test_value_t *right);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_RELATION_H */
