#include <math.h>

#include <lh/core/math/float/expm1.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

lh_void
math_float_expm1_zero_is_zero(lh_test_t *test)
{
    lh_test_check_real_eq(test, lh_math_float_expm1(0.0f), 0.0f);
}

lh_void
math_float_expm1_matches_the_library_over_the_whole_range(lh_test_t *test)
{
    const float xs[] = {-8.0f, -3.5f, -1.0f, -0.125f, 0.125f, 1.0f, 3.5f, 8.0f};

    for (lh_usize_t i_x = 0; i_x < sizeof(xs) / sizeof(xs[0]); ++i_x)
    {
        const float x = xs[i_x];

        const float expected = expm1(x);

        lh_test_at_real(test, x);
        lh_test_check_near(test, lh_math_float_expm1(x), expected, fabs(expected) * 2e-6f + 1e-30f);
    }
}

lh_void
math_float_expm1_keeps_the_digits_of_a_small_argument(lh_test_t *test)
{
    const float xs[] = {1e-6f, 1e-4f, 1e-3f, 0.01f, 0.1f, -1e-4f, -0.1f};

    for (lh_usize_t i_x = 0; i_x < sizeof(xs) / sizeof(xs[0]); ++i_x)
    {
        const float x = xs[i_x];

        const float expected = expm1(x);

        /* The library rounds exp(x) before subtracting one, so the small
           arguments are where the two answers differ: this brick keeps the
           digits of x. */
        lh_test_at_real(test, x);
        lh_test_check_near(test, lh_math_float_expm1(x), expected, fabs(expected) * 2e-6f + 1e-12f);
    }
}

lh_void
math_float_expm1_a_large_argument_does_not_fit_in_a_float(lh_test_t *test)
{
    lh_test_check(test, isinf(lh_math_float_expm1(100.0f)));
}

lh_void
math_float_expm1_a_small_argument_becomes_minus_one(lh_test_t *test)
{
    lh_test_check_real_eq(test, lh_math_float_expm1(-200.0f), -1.0f);
}

lh_void
math_float_expm1_a_nan_stays_a_nan(lh_test_t *test)
{
    lh_test_check(test, isnan(lh_math_float_expm1(NAN)));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(math_float_expm1, zero_is_zero),
    lh_test_entry_of(math_float_expm1, matches_the_library_over_the_whole_range),
    lh_test_entry_of(math_float_expm1, keeps_the_digits_of_a_small_argument),
    lh_test_entry_of(math_float_expm1, a_large_argument_does_not_fit_in_a_float),
    lh_test_entry_of(math_float_expm1, a_small_argument_becomes_minus_one),
    lh_test_entry_of(math_float_expm1, a_nan_stays_a_nan),
};

const lh_test_list_t lh_core_math_float_expm1_tests = lh_test_list_initializer(entries);
