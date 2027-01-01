#include <float.h>
#include <math.h>

#include <lh/core/math/float/log.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

lh_void
math_float_log_one_is_zero(lh_test_t *test)
{
    lh_test_check_real_eq(test, lh_math_float_log(1.0f), 0.0f);
}

lh_void
math_float_log_matches_the_library_over_the_whole_range(lh_test_t *test)
{
    const float xs[] = {1e-30f, 1e-6f, 0.001f, 0.5f, 1.0f, 2.0f, 10.0f, 1000.0f, 1e30f};

    for (lh_usize_t i_x = 0; i_x < sizeof(xs) / sizeof(xs[0]); ++i_x)
    {
        const float x = xs[i_x];

        const float expected = log(x);

        lh_test_at_real(test, x);
        lh_test_check_near(test, lh_math_float_log(x), expected, fabs(expected) * 2e-6f + 1e-7f);
    }
}

lh_void
math_float_log_a_subnormal_number_has_its_log_too(lh_test_t *test)
{
    const float smallest = FLT_TRUE_MIN;

    lh_test_check_near(test, lh_math_float_log(smallest), log(smallest), 1e-3f);
}

lh_void
math_float_log_zero_gives_minus_an_infinity(lh_test_t *test)
{
    lh_test_check(test, isinf(lh_math_float_log(0.0f)));
    lh_test_check_real_lt(test, lh_math_float_log(0.0f), 0.0f);
}

lh_void
math_float_log_a_negative_number_gives_a_nan(lh_test_t *test)
{
    lh_test_check(test, isnan(lh_math_float_log(-1.0f)));
}

lh_void
math_float_log_an_infinity_is_its_own_logarithm(lh_test_t *test)
{
    lh_test_check(test, isinf(lh_math_float_log(INFINITY)));
    lh_test_check_real_gt(test, lh_math_float_log(INFINITY), 0.0f);
}

lh_void
math_float_log_a_nan_stays_a_nan(lh_test_t *test)
{
    lh_test_check(test, isnan(lh_math_float_log(NAN)));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(math_float_log, one_is_zero),
    lh_test_entry_of(math_float_log, matches_the_library_over_the_whole_range),
    lh_test_entry_of(math_float_log, a_subnormal_number_has_its_log_too),
    lh_test_entry_of(math_float_log, zero_gives_minus_an_infinity),
    lh_test_entry_of(math_float_log, a_negative_number_gives_a_nan),
    lh_test_entry_of(math_float_log, an_infinity_is_its_own_logarithm),
    lh_test_entry_of(math_float_log, a_nan_stays_a_nan),
};

const lh_test_list_t lh_core_math_float_log_tests = lh_test_list_initializer(entries);
