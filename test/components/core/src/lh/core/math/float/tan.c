#include <math.h>

#include <lh/core/math/float/sin_cos.h>
#include <lh/core/math/float/tan.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

lh_void
math_float_tan_zero_and_quarter_turn(lh_test_t *test)
{
    lh_test_check_real_eq(test, lh_math_float_tan(0.0f), 0.0f);
    lh_test_check_near(test, lh_math_float_tan(0.78539816f), 1.0f, 1e-6f);
    lh_test_check_near(test, lh_math_float_tan(-0.78539816f), -1.0f, 1e-6f);
}

lh_void
math_float_tan_is_sine_over_cosine(lh_test_t *test)
{
    const float xs[] = {0.1f, 0.55f, 1.2f, -2.0f, 3.0f, 10.0f};

    for (lh_usize_t i_x = 0; i_x < sizeof(xs) / sizeof(xs[0]); ++i_x)
    {
        const float x = xs[i_x];

        float s;
        float c;
        lh_math_float_sin_cos(x, &s, &c);
        lh_test_at_real(test, x);
        lh_test_check_real_eq(test, lh_math_float_tan(x), s / c);
        lh_test_at_real(test, x);
        lh_test_check_near(test, lh_math_float_tan(x), tan(x), 1e-5f * (1.0f + fabs(tan(x))));
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(math_float_tan, zero_and_quarter_turn),
    lh_test_entry_of(math_float_tan, is_sine_over_cosine),
};

const lh_test_list_t lh_core_math_float_tan_tests = lh_test_list_initializer(entries);
