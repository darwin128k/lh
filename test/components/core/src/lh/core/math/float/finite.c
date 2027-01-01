#include <float.h>
#include <math.h>

#include <lh/core/math/float/finite.h>
#include <lh/test/near.h>
#include <lh/test/list.h>

lh_void
math_float_is_finite_numbers_are_finite(lh_test_t *test)
{
    const float xs[] = {0.0f, -0.0f, 1.0f, -1.0f, 1e-45f, FLT_MAX, -FLT_MAX, FLT_MIN};

    for (lh_usize_t i_x = 0; i_x < sizeof(xs) / sizeof(xs[0]); ++i_x)
    {
        const float x = xs[i_x];

        lh_test_at_real(test, x);
        lh_test_check(test, lh_math_float_is_finite(x));
    }
}

lh_void
math_float_is_finite_nan_and_infinities_are_not(lh_test_t *test)
{
    lh_test_check(test, !lh_math_float_is_finite(NAN));
    lh_test_check(test, !lh_math_float_is_finite(INFINITY));
    lh_test_check(test, !lh_math_float_is_finite(-INFINITY));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(math_float_is_finite, numbers_are_finite),
    lh_test_entry_of(math_float_is_finite, nan_and_infinities_are_not),
};

const lh_test_list_t lh_core_math_float_finite_tests = lh_test_list_initializer(entries);
