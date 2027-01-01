/**
 * @file soft.cpp
 * @brief Tests for `lh/core/math/float/sqrt/soft.h`: bit for bit against the host's root.
 */

#include <lh/test/cpp.h>

#include <lh/core/math/float/bits.h>
#include <lh/core/math/float/sqrt/soft.h>

#include <cmath>

namespace
{

lh_u32_t
soft_bits(lh_u32_t bits)
{
    return lh_math_float_to_bits(lh_math_float_sqrt_soft(lh_math_float_from_bits(bits)));
}

lh_u32_t
host_bits(lh_u32_t bits)
{
    return lh_math_float_to_bits(std::sqrt(lh_math_float_from_bits(bits)));
}

/* From one number to the next: a prime, so that every exponent and all the low
   bits of the fraction come up. */
constexpr lh_u32_t sweep_step = 4099U;

TEST(math_float_sqrt_soft, every_kind_of_number_has_the_bits_of_the_host)
{
    for (lh_u32_t bits = 0; bits < LH_MATH_FLOAT_INFINITY_BITS; bits += sweep_step)
    {
        ASSERT_EQ(soft_bits(bits), host_bits(bits)) << bits;
    }
}

TEST(math_float_sqrt_soft, the_edges_of_every_exponent)
{
    for (lh_u32_t exponent = 0; exponent < LH_MATH_FLOAT_EXPONENT_MAX; exponent++)
    {
        const lh_u32_t first = exponent << LH_MATH_FLOAT_MANTISSA_BITS;
        const lh_u32_t last = first + (1U << LH_MATH_FLOAT_MANTISSA_BITS) - 1U;

        for (lh_u32_t bits : {first, first + 1U, last - 1U, last})
        {
            ASSERT_EQ(soft_bits(bits), host_bits(bits)) << bits;
        }
    }
}

TEST(math_float_sqrt_soft, zero_keeps_its_sign)
{
    EXPECT_EQ(soft_bits(0U), 0U);
    EXPECT_EQ(soft_bits(1U << LH_MATH_FLOAT_SIGN_SHIFT), 1U << LH_MATH_FLOAT_SIGN_SHIFT);
}

TEST(math_float_sqrt_soft, negative_is_nan)
{
    EXPECT_TRUE(std::isnan(lh_math_float_sqrt_soft(-1.0f)));
    EXPECT_TRUE(std::isnan(lh_math_float_sqrt_soft(-1e-40f)));
    EXPECT_TRUE(std::isnan(lh_math_float_sqrt_soft(-INFINITY)));
}

TEST(math_float_sqrt_soft, infinity_and_nan_give_themselves)
{
    EXPECT_EQ(soft_bits(LH_MATH_FLOAT_INFINITY_BITS), LH_MATH_FLOAT_INFINITY_BITS);
    EXPECT_EQ(soft_bits(LH_MATH_FLOAT_NAN_BITS), LH_MATH_FLOAT_NAN_BITS);
}

} // namespace
