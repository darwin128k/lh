#include <lh/core/math/float/round.h>
#include <lh/test/near.h>
#include <lh/test/list.h>

lh_void
math_float_round_floor_to_int(lh_test_t *test)
{
    lh_test_check_eq(test, lh_math_float_floor_to_int(0.0f), 0);
    lh_test_check_eq(test, lh_math_float_floor_to_int(-0.0f), 0);
    lh_test_check_eq(test, lh_math_float_floor_to_int(2.0f), 2);
    lh_test_check_eq(test, lh_math_float_floor_to_int(2.7f), 2);
    lh_test_check_eq(test, lh_math_float_floor_to_int(0.5f), 0);
    lh_test_check_eq(test, lh_math_float_floor_to_int(-0.5f), -1);
    lh_test_check_eq(test, lh_math_float_floor_to_int(-2.0f), -2);
    lh_test_check_eq(test, lh_math_float_floor_to_int(-2.3f), -3);
}

lh_void
math_float_round_ceil_to_int(lh_test_t *test)
{
    lh_test_check_eq(test, lh_math_float_ceil_to_int(0.0f), 0);
    lh_test_check_eq(test, lh_math_float_ceil_to_int(-0.0f), 0);
    lh_test_check_eq(test, lh_math_float_ceil_to_int(2.0f), 2);
    lh_test_check_eq(test, lh_math_float_ceil_to_int(2.1f), 3);
    lh_test_check_eq(test, lh_math_float_ceil_to_int(0.5f), 1);
    lh_test_check_eq(test, lh_math_float_ceil_to_int(-0.5f), 0);
    lh_test_check_eq(test, lh_math_float_ceil_to_int(-2.0f), -2);
    lh_test_check_eq(test, lh_math_float_ceil_to_int(-2.7f), -2);
}

lh_void
math_float_round_floor_and_ceil_bracket_every_value(lh_test_t *test)
{
    for (int i = -1000; i <= 1000; ++i)
    {
        const float x = (float)i * 0.37f;
        const int lo = lh_math_float_floor_to_int(x);
        const int hi = lh_math_float_ceil_to_int(x);

        lh_test_at_real(test, x);
        lh_test_check_real_le(test, (float)lo, x);
        lh_test_at_real(test, x);
        lh_test_check_real_ge(test, (float)hi, x);
        lh_test_at_real(test, x);
        lh_test_check_le(test, hi - lo, 1);
        lh_test_at_real(test, x);
        lh_test_check_eq(test, hi == lo, (float)lo == x);
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(math_float_round, floor_to_int),
    lh_test_entry_of(math_float_round, ceil_to_int),
    lh_test_entry_of(math_float_round, floor_and_ceil_bracket_every_value),
};

const lh_test_list_t lh_core_math_float_round_tests = lh_test_list_initializer(entries);
