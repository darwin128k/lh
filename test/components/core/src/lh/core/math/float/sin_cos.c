#include <math.h>

#include <lh/core/math/float/sin_cos.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

static const float pi = 3.14159265358979f;

lh_void
expect_sin_cos(lh_test_t *test, float x, float tolerance)
{
    float s = 2.0f;
    float c = 2.0f;

    lh_math_float_sin_cos(x, &s, &c);
    lh_test_at_real(test, x);
    lh_test_check_near(test, s, sin((double)x), tolerance);
    lh_test_at_real(test, x);
    lh_test_check_near(test, c, cos((double)x), tolerance);
}

lh_void
math_float_sin_cos_zero(lh_test_t *test)
{
    float s = 2.0f;
    float c = 2.0f;

    lh_math_float_sin_cos(0.0f, &s, &c);
    lh_test_check_real_eq(test, s, 0.0f);
    lh_test_check_real_eq(test, c, 1.0f);
}

lh_void
math_float_sin_cos_quadrant_angles(lh_test_t *test)
{
    expect_sin_cos(test, pi / 2.0f, 1e-6f);
    expect_sin_cos(test, pi, 1e-6f);
    expect_sin_cos(test, 3.0f * pi / 2.0f, 1e-6f);
    expect_sin_cos(test, 2.0f * pi, 1e-6f);
    expect_sin_cos(test, pi / 6.0f, 1e-6f);
    expect_sin_cos(test, pi / 4.0f, 1e-6f);
}

lh_void
math_float_sin_cos_negative_angles_are_odd_and_even(lh_test_t *test)
{
    const float xs[] = {0.1f, 0.5f, 1.0f, 2.5f, 4.0f, 10.0f};

    for (lh_usize_t i_x = 0; i_x < sizeof(xs) / sizeof(xs[0]); ++i_x)
    {
        const float x = xs[i_x];

        float s_pos;
        float c_pos;
        float s_neg;
        float c_neg;

        lh_math_float_sin_cos(x, &s_pos, &c_pos);
        lh_math_float_sin_cos(-x, &s_neg, &c_neg);
        lh_test_at_real(test, x);
        lh_test_check_float_eq(test, s_neg, -s_pos);
        lh_test_at_real(test, x);
        lh_test_check_float_eq(test, c_neg, c_pos);
        expect_sin_cos(test, -x, 2e-6f);
    }
}

lh_void
math_float_sin_cos_a_sweep_matches_libm_within_a_few_ulp(lh_test_t *test)
{
    for (int i = -2000; i <= 2000; ++i)
    {
        const float x = (float)i * 0.01f;

        expect_sin_cos(test, x, 2e-6f);
    }
}

lh_void
math_float_sin_cos_large_angles_stay_accurate(lh_test_t *test)
{
    expect_sin_cos(test, 1000.0f, 1e-4f);
    expect_sin_cos(test, -12345.0f, 1e-3f);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(math_float_sin_cos, zero),
    lh_test_entry_of(math_float_sin_cos, quadrant_angles),
    lh_test_entry_of(math_float_sin_cos, negative_angles_are_odd_and_even),
    lh_test_entry_of(math_float_sin_cos, a_sweep_matches_libm_within_a_few_ulp),
    lh_test_entry_of(math_float_sin_cos, large_angles_stay_accurate),
};

const lh_test_list_t lh_core_math_float_sin_cos_tests = lh_test_list_initializer(entries);
