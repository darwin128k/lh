#include <lh/test/relation.h>

#include <lh/core/util/return.h>

lh_bool_t
lh_test_relation_holds(lh_test_relation_t self, const lh_test_value_t *left,
                       const lh_test_value_t *right)
{
    lh_return_ifn(lh_test_value_is_comparable(left, right), lh_bool_false);
    switch (self)
    {
    case lh_test_relation_eq:
        return lh_test_value_is_equal(left, right);
    case lh_test_relation_ne:
        return !lh_test_value_is_equal(left, right);
    case lh_test_relation_lt:
        return lh_test_value_is_less(left, right);
    case lh_test_relation_le:
        return !lh_test_value_is_less(right, left);
    case lh_test_relation_gt:
        return lh_test_value_is_less(right, left);
    case lh_test_relation_ge:
        return !lh_test_value_is_less(left, right);
    default:
        return lh_bool_false;
    }
}
