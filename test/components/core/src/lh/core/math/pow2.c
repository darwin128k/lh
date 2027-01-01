/**
 * @file pow2.c
 * @brief The power of two a binary mantissa is scaled by.
 */

#include <lh/core/math/pow2.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

#if LH_REAL_ENABLED

lh_void
math_pow2_real_is_exact_for_both_signs_of_the_shift(lh_test_t *test)
{
    lh_test_check_real_eq(test, lh_math_pow2_real(0), (lh_real_t)1.0f);
    lh_test_check_real_eq(test, lh_math_pow2_real(1), (lh_real_t)2.0f);
    lh_test_check_real_eq(test, lh_math_pow2_real(10), (lh_real_t)1024.0f);
    lh_test_check_real_eq(test, lh_math_pow2_real(64), (lh_real_t)18446744073709551616.0f);
    lh_test_check_real_eq(test, lh_math_pow2_real(-1), (lh_real_t)0.5f);
    lh_test_check_real_eq(test, lh_math_pow2_real(-20), (lh_real_t)(1.0f / 1048576.0f));
}

#    if LH_LIBRARY_OPTION_REAL == LH_REAL_DOUBLE
lh_void
math_pow2_real_covers_the_whole_range_of_an_ibm_exponent(lh_test_t *test)
{
    /* 4 * (exponent - 70) for an exponent field of 0 and of 127: both ends are
       far outside what a `float` can hold, so this is a double build only. */
    lh_test_check_real_eq(test, lh_math_pow2_real(-280), 1.0 / lh_math_pow2_real(280));
    lh_test_check_real_eq(test, lh_math_pow2_real(228), lh_math_pow2_real(228 - 1) * 2.0);
    lh_test_check_real_eq(test, lh_math_pow2_real(-280) * lh_math_pow2_real(280), 1.0);
}
#    endif /* LH_REAL_DOUBLE */

#endif /* LH_REAL_ENABLED */

static const lh_test_entry_t entries[] = {
#if LH_REAL_ENABLED
    lh_test_entry_of(math_pow2_real, is_exact_for_both_signs_of_the_shift),
#endif /* LH_REAL_ENABLED */
#if LH_REAL_ENABLED && LH_LIBRARY_OPTION_REAL == LH_REAL_DOUBLE
    lh_test_entry_of(math_pow2_real, covers_the_whole_range_of_an_ibm_exponent),
#endif /* LH_REAL_ENABLED && LH_LIBRARY_OPTION_REAL == LH_REAL_DOUBLE */
};

const lh_test_list_t lh_core_math_pow2_tests = lh_test_list_initializer(entries);
