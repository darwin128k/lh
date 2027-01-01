#include <math.h>

#include <lh/core/math/float/tanh.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

lh_void
math_float_tanh_zero_is_zero(lh_test_t *test)
{
    lh_test_check_real_eq(test, lh_math_float_tanh(0.0f), 0.0f);
}

lh_void
math_float_tanh_matches_the_library_over_the_whole_range(lh_test_t *test)
{
    const float xs[] = {-8.0f, -3.5f, -1.0f, -0.125f, 0.125f, 1.0f, 3.5f, 8.0f};

    for (lh_usize_t i_x = 0; i_x < sizeof(xs) / sizeof(xs[0]); ++i_x)
    {
        const float x = xs[i_x];

        const float expected = tanh(x);

        lh_test_at_real(test, x);
        lh_test_check_near(test, lh_math_float_tanh(x), expected, fabs(expected) * 2e-6f + 1e-7f);
    }
}

lh_void
math_float_tanh_keeps_the_digits_of_a_small_argument(lh_test_t *test)
{
    const float xs[] = {1e-6f, 1e-4f, 1e-3f, 0.01f, 0.1f};

    for (lh_usize_t i_x = 0; i_x < sizeof(xs) / sizeof(xs[0]); ++i_x)
    {
        const float x = xs[i_x];

        const float expected = tanh(x);

        lh_test_at_real(test, x);
        lh_test_check_near(test, lh_math_float_tanh(x), expected, fabs(expected) * 2e-6f);
    }
}

lh_void
math_float_tanh_is_odd(lh_test_t *test)
{
    const float xs[] = {0.25f, 1.0f, 4.0f};

    for (lh_usize_t i_x = 0; i_x < sizeof(xs) / sizeof(xs[0]); ++i_x)
    {
        const float x = xs[i_x];

        lh_test_at_real(test, x);
        lh_test_check_float_eq(test, lh_math_float_tanh(-x), -lh_math_float_tanh(x));
    }
}

lh_void
math_float_tanh_a_large_argument_is_one(lh_test_t *test)
{
    lh_test_check_real_eq(test, lh_math_float_tanh(20.0f), 1.0f);
    lh_test_check_real_eq(test, lh_math_float_tanh(-20.0f), -1.0f);
}

lh_void
math_float_tanh_a_nan_stays_a_nan(lh_test_t *test)
{
    lh_test_check(test, isnan(lh_math_float_tanh(NAN)));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(math_float_tanh, zero_is_zero),
    lh_test_entry_of(math_float_tanh, matches_the_library_over_the_whole_range),
    lh_test_entry_of(math_float_tanh, keeps_the_digits_of_a_small_argument),
    lh_test_entry_of(math_float_tanh, is_odd),
    lh_test_entry_of(math_float_tanh, a_large_argument_is_one),
    lh_test_entry_of(math_float_tanh, a_nan_stays_a_nan),
};

const lh_test_list_t lh_core_math_float_tanh_tests = lh_test_list_initializer(entries);
