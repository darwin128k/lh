/**
 * @file scale.cpp
 * @brief The power-of-two scale of an XPORT number.
 */

#include <gtest/gtest.h>

#include <lh/core/real.h>
#include <lh/core/xpt/scale.h>

#if LH_REAL_ENABLED

TEST(xpt_scale_pow2, is_exact_for_both_signs_of_the_shift)
{
    EXPECT_EQ(lh_xpt_scale_pow2(0), static_cast<lh_real_t>(1.0f));
    EXPECT_EQ(lh_xpt_scale_pow2(1), static_cast<lh_real_t>(2.0f));
    EXPECT_EQ(lh_xpt_scale_pow2(10), static_cast<lh_real_t>(1024.0f));
    EXPECT_EQ(lh_xpt_scale_pow2(64), static_cast<lh_real_t>(18446744073709551616.0f));
    EXPECT_EQ(lh_xpt_scale_pow2(-1), static_cast<lh_real_t>(0.5f));
    EXPECT_EQ(lh_xpt_scale_pow2(-20), static_cast<lh_real_t>(1.0f / 1048576.0f));
}

#if LH_LIBRARY_OPTION_REAL == LH_REAL_DOUBLE
TEST(xpt_scale_pow2, covers_the_whole_range_of_an_ibm_exponent)
{
    /* 4 * (exponent - 70) for an exponent field of 0 and of 127: both ends are
       far outside what a `float` can hold, so this is a double build only. */
    EXPECT_EQ(lh_xpt_scale_pow2(-280), 1.0 / lh_xpt_scale_pow2(280));
    EXPECT_EQ(lh_xpt_scale_pow2(228), lh_xpt_scale_pow2(228 - 1) * 2.0);
    EXPECT_EQ(lh_xpt_scale_pow2(-280) * lh_xpt_scale_pow2(280), 1.0);
}
#endif /* LH_REAL_DOUBLE */

#endif /* LH_REAL_ENABLED */
