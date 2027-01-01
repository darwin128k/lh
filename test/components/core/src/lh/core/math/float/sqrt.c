#include <math.h>

#include <lh/core/math/float/sqrt.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

lh_void
math_float_sqrt_exact_squares(lh_test_t *test)
{
    lh_test_check_real_eq(test, lh_math_float_sqrt(1.0f), 1.0f);
    lh_test_check_real_eq(test, lh_math_float_sqrt(4.0f), 2.0f);
    lh_test_check_real_eq(test, lh_math_float_sqrt(144.0f), 12.0f);
    lh_test_check_real_eq(test, lh_math_float_sqrt(0.25f), 0.5f);
}

lh_void
math_float_sqrt_ordinary_values_are_the_correctly_rounded_root(lh_test_t *test)
{
    const float xs[] = {2.0f, 3.0f, 10.0f, 0.001f, 12345.678f, 1e-30f, 1e30f};

    for (lh_usize_t i_x = 0; i_x < sizeof(xs) / sizeof(xs[0]); ++i_x)
    {
        const float x = xs[i_x];

        lh_test_at_real(test, x);
        lh_test_check_float_eq(test, lh_math_float_sqrt(x), sqrt(x));
    }
}

lh_void
math_float_sqrt_zero_keeps_its_sign(lh_test_t *test)
{
    lh_test_check_real_eq(test, lh_math_float_sqrt(0.0f), 0.0f);
    lh_test_check(test, signbit(lh_math_float_sqrt(-0.0f)));
}

lh_void
math_float_sqrt_negative_is_nan(lh_test_t *test)
{
    lh_test_check(test, isnan(lh_math_float_sqrt(-1.0f)));
    lh_test_check(test, isnan(lh_math_float_sqrt(-1e-20f)));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(math_float_sqrt, exact_squares),
    lh_test_entry_of(math_float_sqrt, ordinary_values_are_the_correctly_rounded_root),
    lh_test_entry_of(math_float_sqrt, zero_keeps_its_sign),
    lh_test_entry_of(math_float_sqrt, negative_is_nan),
};

const lh_test_list_t lh_core_math_float_sqrt_tests = lh_test_list_initializer(entries);
