#include <math.h>

#include <lh/core/math/float/pow.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

lh_void
math_float_pow_one_to_any_power_is_one(lh_test_t *test)
{
    lh_test_check_real_eq(test, lh_math_float_pow(1.0f, 7.0f), 1.0f);
    lh_test_check_real_eq(test, lh_math_float_pow(1.0f, -7.0f), 1.0f);
    lh_test_check_real_eq(test, lh_math_float_pow(1.0f, 0.5f), 1.0f);
}

lh_void
math_float_pow_any_number_to_the_zero_is_one(lh_test_t *test)
{
    lh_test_check_real_eq(test, lh_math_float_pow(3.0f, 0.0f), 1.0f);
    lh_test_check_real_eq(test, lh_math_float_pow(-3.0f, 0.0f), 1.0f);
    lh_test_check_real_eq(test, lh_math_float_pow(0.0f, 0.0f), 1.0f);
}

lh_void
math_float_pow_a_whole_exponent_keeps_the_digits_of_the_base(lh_test_t *test)
{
    lh_test_check_real_eq(test, lh_math_float_pow(2.0f, 10.0f), 1024.0f);
    lh_test_check_real_eq(test, lh_math_float_pow(3.0f, 3.0f), 27.0f);
    lh_test_check_real_eq(test, lh_math_float_pow(0.5f, 2.0f), 0.25f);
    lh_test_check_real_eq(test, lh_math_float_pow(-2.0f, 3.0f), -8.0f);
    lh_test_check_real_eq(test, lh_math_float_pow(-2.0f, 4.0f), 16.0f);
}

lh_void
math_float_pow_matches_the_library_over_the_whole_range(lh_test_t *test)
{
    const float xs[] = {0.5f, 2.0f, 10.0f, 0.75f, 123.5f};

    for (lh_usize_t i_x = 0; i_x < sizeof(xs) / sizeof(xs[0]); ++i_x)
    {
        const float x = xs[i_x];

        const float ys[] = {-3.0f, -0.5f, 0.25f, 2.0f, 5.0f};

        for (lh_usize_t i_y = 0; i_y < sizeof(ys) / sizeof(ys[0]); ++i_y)
        {
            const float y = ys[i_y];

            const float expected = pow(x, y);

            lh_test_at_real(test, x);
            lh_test_at_real(test, y);
            lh_test_check_near(test, lh_math_float_pow(x, y), expected,
                               fabs(expected) * 1e-5f + 1e-7f);
        }
    }
}

lh_void
math_float_pow_a_negative_base_with_a_fractional_exponent_has_no_answer(lh_test_t *test)
{
    lh_test_check(test, isnan(lh_math_float_pow(-2.0f, 0.5f)));
    lh_test_check(test, isnan(lh_math_float_pow(-2.0f, 1.5f)));
}

lh_void
math_float_pow_zero_to_a_power(lh_test_t *test)
{
    lh_test_check_real_eq(test, lh_math_float_pow(0.0f, 3.0f), 0.0f);
    lh_test_check(test, isinf(lh_math_float_pow(0.0f, -3.0f)));
}

lh_void
math_float_pow_a_nan_stays_a_nan(lh_test_t *test)
{
    lh_test_check(test, isnan(lh_math_float_pow(NAN, 2.0f)));
    lh_test_check(test, isnan(lh_math_float_pow(2.0f, NAN)));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(math_float_pow, one_to_any_power_is_one),
    lh_test_entry_of(math_float_pow, any_number_to_the_zero_is_one),
    lh_test_entry_of(math_float_pow, a_whole_exponent_keeps_the_digits_of_the_base),
    lh_test_entry_of(math_float_pow, matches_the_library_over_the_whole_range),
    lh_test_entry_of(math_float_pow, a_negative_base_with_a_fractional_exponent_has_no_answer),
    lh_test_entry_of(math_float_pow, zero_to_a_power),
    lh_test_entry_of(math_float_pow, a_nan_stays_a_nan),
};

const lh_test_list_t lh_core_math_float_pow_tests = lh_test_list_initializer(entries);
