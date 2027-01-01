#include <lh/core/numeric/float.h>
#include <lh/test/near.h>
#include <lh/test/list.h>

lh_void
numeric_float_min_is_positive(lh_test_t *test)
{
    lh_test_check_real_gt(test, LH_FLOAT_T_MIN, 0.0f);
}

lh_void
numeric_float_max_is_greater_than_min(lh_test_t *test)
{
    lh_test_check_real_gt(test, LH_FLOAT_T_MAX, LH_FLOAT_T_MIN);
}

lh_void
numeric_float_eps_is_between_zero_and_one(lh_test_t *test)
{
    lh_test_check_real_gt(test, LH_FLOAT_T_EPS, 0.0f);
    lh_test_check_real_lt(test, LH_FLOAT_T_EPS, 1.0f);
}

lh_void
numeric_float_one_plus_eps_differs_from_one(lh_test_t *test)
{
    volatile lh_float_t one = 1.0f;
    volatile lh_float_t sum = one + LH_FLOAT_T_EPS;
    lh_test_check_real_ne(test, sum, one);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(numeric_float, min_is_positive),
    lh_test_entry_of(numeric_float, max_is_greater_than_min),
    lh_test_entry_of(numeric_float, eps_is_between_zero_and_one),
    lh_test_entry_of(numeric_float, one_plus_eps_differs_from_one),
};

const lh_test_list_t lh_core_numeric_float_tests = lh_test_list_initializer(entries);
