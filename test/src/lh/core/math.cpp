#include <gtest/gtest.h>
#include <type_traits>

#include <lh/config.h>
#include <lh/core/numeric/float.h>
#include <lh/core/math.h>

TEST(math_scalar, is_int)
{
    EXPECT_TRUE((std::is_same<lh_math_scalar_t, lh_int_t>::value));
    EXPECT_EQ(lh_math_scalar(3.9), 3);
    EXPECT_EQ(lh_math_scalar(-2), -2);
}

TEST(math_fscalar, is_float)
{
    EXPECT_TRUE((std::is_same<lh_math_fscalar_t, lh_float_t>::value));
    EXPECT_FLOAT_EQ(lh_math_fscalar(3.9), 3.9f);
    EXPECT_FLOAT_EQ(lh_math_fscalar(-2), -2.f);
}

/* -- floor_div / floor_mod ------------------------------------------------- */

TEST(math_floor_div, rounds_toward_negative_infinity)
{
    EXPECT_EQ(lh_math_floor_div(7, 2), 3);
    EXPECT_EQ(lh_math_floor_div(-7, 2), -4);
    EXPECT_EQ(lh_math_floor_div(-6, 2), -3);
    EXPECT_EQ(lh_math_floor_div(6, 2), 3);
}

TEST(math_floor_div_s32, rounds_like_the_64_bit_one)
{
    for (lh_s32_t a = -20; a <= 20; ++a)
    {
        for (lh_s32_t b : {-7, -3, -1, 1, 2, 8})
        {
            EXPECT_EQ(lh_math_floor_div_s32(a, b), lh_math_floor_div(a, b)) << a << " " << b;
        }
    }
    EXPECT_EQ(lh_math_floor_div_s32(-32768 - 320, 8), -4136);
}

TEST(math_floor_mod, always_has_sign_of_divisor)
{
    EXPECT_EQ(lh_math_floor_mod(7, 2), 1);
    EXPECT_EQ(lh_math_floor_mod(-7, 2), 1);
    EXPECT_EQ(lh_math_floor_mod(-6, 2), 0);
}

/* -- div_round / div_ceil -------------------------------------------------- */

TEST(math_div_round, half_up_non_negative)
{
    EXPECT_EQ(lh_math_div_round(0U, 3U), 0U);
    EXPECT_EQ(lh_math_div_round(1U, 3U), 0U);
    EXPECT_EQ(lh_math_div_round(2U, 3U), 1U);
    EXPECT_EQ(lh_math_div_round(10, 4), 3);
    EXPECT_EQ(lh_math_div_round(255 * 128, 256), 128);
}

TEST(math_div_ceil, round_up_non_negative)
{
    EXPECT_EQ(lh_math_div_ceil(0U, 8U), 0U);
    EXPECT_EQ(lh_math_div_ceil(1U, 8U), 1U);
    EXPECT_EQ(lh_math_div_ceil(8U, 8U), 1U);
    EXPECT_EQ(lh_math_div_ceil(9U, 8U), 2U);
    EXPECT_EQ(lh_math_div_ceil(56U, 8U), 7U);
    EXPECT_EQ(lh_math_div_ceil(10, 4), 3);
    EXPECT_EQ(lh_math_div_ceil(12, 4), 3);
    EXPECT_EQ(lh_math_div_ceil(7, 1), 7);
}

/* -- add_over_max_exclusive ------------------------------------------------ */

TEST(math_add_over_max_exclusive, unsigned_no_overflow)
{
    EXPECT_FALSE(lh_math_add_over_max_exclusive(2u, 1u, 5u)); // 3 < 5
    EXPECT_FALSE(lh_math_add_over_max_exclusive(4u, 1u, 5u)); // 5 == 5, exclusive: ok
    EXPECT_FALSE(lh_math_add_over_max_exclusive(0u, 0u, 5u)); // b=0: guard false
}

TEST(math_add_over_max_exclusive, unsigned_overflow)
{
    EXPECT_TRUE(lh_math_add_over_max_exclusive(5u, 1u, 5u)); // 6 > 5
    EXPECT_TRUE(lh_math_add_over_max_exclusive(3u, 3u, 5u)); // 6 > 5
}

TEST(math_add_over_max_exclusive, unsigned_b_exceeds_max)
{
    EXPECT_TRUE(lh_math_add_over_max_exclusive(0u, 3u, 2u)); // b > max: 3 > 2
    EXPECT_TRUE(lh_math_add_over_max_exclusive(1u, 3u, 2u)); // b > max: 4 > 2
    EXPECT_TRUE(lh_math_add_over_max_exclusive(0u, 1u, 0u)); // b > max=0: 1 > 0
}

TEST(math_add_over_max_exclusive, signed_negative_range_no_overflow)
{
    EXPECT_FALSE(lh_math_add_over_max_exclusive(-7, 1, -2)); // -6 < -2
    EXPECT_FALSE(lh_math_add_over_max_exclusive(-3, 1, -2)); // -2 == -2, exclusive: ok
}

TEST(math_add_over_max_exclusive, signed_negative_range_overflow)
{
    EXPECT_TRUE(lh_math_add_over_max_exclusive(-3, 2, -2)); // -1 > -2
    EXPECT_TRUE(lh_math_add_over_max_exclusive(-2, 1, -2)); // -1 > -2
}

/* -- add_over_max_inclusive ------------------------------------------------ */

TEST(math_add_over_max_inclusive, unsigned_no_overflow)
{
    EXPECT_FALSE(lh_math_add_over_max_inclusive(2u, 1u, 5u)); // 3 < 5
    EXPECT_FALSE(lh_math_add_over_max_inclusive(3u, 1u, 5u)); // 4 < 5
}

TEST(math_add_over_max_inclusive, unsigned_at_boundary)
{
    EXPECT_TRUE(lh_math_add_over_max_inclusive(4u, 1u, 5u)); // 5 >= 5, inclusive: overflow
    EXPECT_TRUE(lh_math_add_over_max_inclusive(5u, 0u, 5u)); // b=0: a >= max
}

TEST(math_add_over_max_inclusive, unsigned_overflow)
{
    EXPECT_TRUE(lh_math_add_over_max_inclusive(5u, 1u, 5u)); // 6 >= 5
}

TEST(math_add_over_max_inclusive, unsigned_b_exceeds_max)
{
    EXPECT_TRUE(lh_math_add_over_max_inclusive(0u, 3u, 2u)); // b > max: 3 >= 2
    EXPECT_TRUE(lh_math_add_over_max_inclusive(1u, 3u, 2u)); // b > max: 4 >= 2
    EXPECT_TRUE(lh_math_add_over_max_inclusive(0u, 1u, 0u)); // b > max=0: 1 >= 0
}

TEST(math_add_over_max_inclusive, signed_negative_range_no_overflow)
{
    EXPECT_FALSE(lh_math_add_over_max_inclusive(-7, 1, -2)); // -6 < -2
    EXPECT_FALSE(lh_math_add_over_max_inclusive(-4, 1, -2)); // -3 < -2
}

TEST(math_add_over_max_inclusive, signed_negative_range_overflow)
{
    EXPECT_TRUE(lh_math_add_over_max_inclusive(-3, 1, -2)); // -2 >= -2, inclusive
    EXPECT_TRUE(lh_math_add_over_max_inclusive(-3, 2, -2)); // -1 >= -2
}

/* -- add_below_min_exclusive ----------------------------------------------- */

TEST(math_add_below_min_exclusive, signed_no_underflow)
{
    EXPECT_FALSE(lh_math_add_below_min_exclusive(-7, -2, -10)); // -9 > -10
    EXPECT_FALSE(lh_math_add_below_min_exclusive(-9, -1, -10)); // -10 == -10, exclusive: ok
    EXPECT_FALSE(lh_math_add_below_min_exclusive(-7, 1, -10));  // b>0: guard false
}

TEST(math_add_below_min_exclusive, signed_underflow)
{
    EXPECT_TRUE(lh_math_add_below_min_exclusive(-9, -2, -10));  // -11 < -10
    EXPECT_TRUE(lh_math_add_below_min_exclusive(-10, -1, -10)); // -11 < -10
}

TEST(math_add_below_min_exclusive, signed_positive_range)
{
    EXPECT_FALSE(lh_math_add_below_min_exclusive(5, -2, 3)); // 3 == 3, exclusive: ok
    EXPECT_TRUE(lh_math_add_below_min_exclusive(5, -3, 3));  // 2 < 3
}

/* -- add_below_min_inclusive ----------------------------------------------- */

TEST(math_add_below_min_inclusive, signed_no_underflow)
{
    EXPECT_FALSE(lh_math_add_below_min_inclusive(-7, -2, -10)); // -9 > -10
    EXPECT_FALSE(lh_math_add_below_min_inclusive(-7, 1, -10));  // b>0: guard false
}

TEST(math_add_below_min_inclusive, signed_at_boundary)
{
    EXPECT_TRUE(lh_math_add_below_min_inclusive(-9, -1, -10)); // -10 <= -10, inclusive
    EXPECT_TRUE(lh_math_add_below_min_inclusive(-10, 0, -10)); // b=0: a <= min
}

TEST(math_add_below_min_inclusive, signed_underflow)
{
    EXPECT_TRUE(lh_math_add_below_min_inclusive(-9, -2, -10));  // -11 < -10
    EXPECT_TRUE(lh_math_add_below_min_inclusive(-10, -1, -10)); // -11 < -10
}

TEST(math_add_below_min_inclusive, signed_positive_range)
{
    EXPECT_FALSE(lh_math_add_below_min_inclusive(5, -1, 3)); // 4 > 3
    EXPECT_TRUE(lh_math_add_below_min_inclusive(5, -2, 3));  // 3 <= 3, inclusive
    EXPECT_TRUE(lh_math_add_below_min_inclusive(5, -3, 3));  // 2 < 3
}
