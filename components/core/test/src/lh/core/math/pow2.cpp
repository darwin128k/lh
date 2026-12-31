/**
 * @file pow2.cpp
 * @brief The power of two a binary mantissa is scaled by.
 */

#include <gtest/gtest.h>

#include <lh/core/math/pow2.h>

#if LH_REAL_ENABLED

TEST(math_pow2_real, is_exact_for_both_signs_of_the_shift)
{
    EXPECT_EQ(lh_math_pow2_real(0), static_cast<lh_real_t>(1.0f));
    EXPECT_EQ(lh_math_pow2_real(1), static_cast<lh_real_t>(2.0f));
    EXPECT_EQ(lh_math_pow2_real(10), static_cast<lh_real_t>(1024.0f));
    EXPECT_EQ(lh_math_pow2_real(64), static_cast<lh_real_t>(18446744073709551616.0f));
    EXPECT_EQ(lh_math_pow2_real(-1), static_cast<lh_real_t>(0.5f));
    EXPECT_EQ(lh_math_pow2_real(-20), static_cast<lh_real_t>(1.0f / 1048576.0f));
}

#if LH_LIBRARY_OPTION_REAL == LH_REAL_DOUBLE
TEST(math_pow2_real, covers_the_whole_range_of_an_ibm_exponent)
{
    /* 4 * (exponent - 70) for an exponent field of 0 and of 127: both ends are
       far outside what a `float` can hold, so this is a double build only. */
    EXPECT_EQ(lh_math_pow2_real(-280), 1.0 / lh_math_pow2_real(280));
    EXPECT_EQ(lh_math_pow2_real(228), lh_math_pow2_real(228 - 1) * 2.0);
    EXPECT_EQ(lh_math_pow2_real(-280) * lh_math_pow2_real(280), 1.0);
}
#endif /* LH_REAL_DOUBLE */

#endif /* LH_REAL_ENABLED */
