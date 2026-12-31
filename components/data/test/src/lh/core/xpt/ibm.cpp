/**
 * @file ibm.cpp
 * @brief The IBM System/360 float of one XPORT numeric cell.
 */

#include <gtest/gtest.h>

#include <lh/core/real.h>
#include <lh/core/xpt/ibm.h>
#include <lh/expect/death.h>

namespace
{

/* 1.0: exponent 65, mantissa 0x100000, positive. */
const lh_byte_t k_one[] = {0x41, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
/* 2.5: exponent 65, mantissa 0x280000, positive. */
const lh_byte_t k_two_and_a_half[] = {0x41, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
/* -1.0: the same as k_one with the sign bit set. */
const lh_byte_t k_minus_one[] = {0xC1, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
/* 100.0: exponent 66, mantissa 0x640000. */
const lh_byte_t k_hundred[] = {0x42, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
/* The missing value: a dot in the first byte. */
const lh_byte_t k_missing[] = {0x2E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
/* A true zero: every byte zero. */
const lh_byte_t k_zero[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

} // namespace

TEST(xpt_ibm_is_missing, is_the_dot_in_the_first_byte)
{
    EXPECT_TRUE(lh_xpt_ibm_is_missing(k_missing));
    EXPECT_FALSE(lh_xpt_ibm_is_missing(k_one));
    EXPECT_FALSE(lh_xpt_ibm_is_missing(k_zero));
}

TEST(xpt_ibm_is_negative, is_the_top_bit_of_the_first_byte)
{
    EXPECT_TRUE(lh_xpt_ibm_is_negative(k_minus_one));
    EXPECT_FALSE(lh_xpt_ibm_is_negative(k_one));
    EXPECT_FALSE(lh_xpt_ibm_is_negative(k_missing));
}

TEST(xpt_ibm_get_exponent, masks_the_sign_bit_away)
{
    EXPECT_EQ(lh_xpt_ibm_get_exponent(k_one), 65U);
    EXPECT_EQ(lh_xpt_ibm_get_exponent(k_minus_one), 65U);
    EXPECT_EQ(lh_xpt_ibm_get_exponent(k_hundred), 66U);
    EXPECT_EQ(lh_xpt_ibm_get_exponent(k_zero), 0U);
}

TEST(xpt_ibm_get_mantissa, reads_bytes_one_to_three_big_endian)
{
    const lh_byte_t cell[] = {0x41, 0x12, 0x34, 0x56, 0xFF, 0xFF, 0xFF, 0xFF};

    EXPECT_EQ(lh_xpt_ibm_get_mantissa(cell), 0x123456U);
    EXPECT_EQ(lh_xpt_ibm_get_mantissa(k_one), 0x100000U);
    EXPECT_EQ(lh_xpt_ibm_get_mantissa(k_zero), 0U);
}

TEST(xpt_ibm_get_shift, is_four_times_the_exponent_below_seventy)
{
    EXPECT_EQ(lh_xpt_ibm_get_shift(k_one), -20);
    EXPECT_EQ(lh_xpt_ibm_get_shift(k_hundred), -16);
    EXPECT_EQ(lh_xpt_ibm_get_shift(k_zero), -280);
}

#if LH_REAL_ENABLED
TEST(xpt_ibm_get_value, decodes_the_values_a_file_holds)
{
    EXPECT_EQ(lh_xpt_ibm_get_value(k_one), static_cast<lh_real_t>(1.0f));
    EXPECT_EQ(lh_xpt_ibm_get_value(k_two_and_a_half), static_cast<lh_real_t>(2.5f));
    EXPECT_EQ(lh_xpt_ibm_get_value(k_minus_one), static_cast<lh_real_t>(-1.0f));
    EXPECT_EQ(lh_xpt_ibm_get_value(k_hundred), static_cast<lh_real_t>(100.0f));
    EXPECT_EQ(lh_xpt_ibm_get_value(k_zero), static_cast<lh_real_t>(0.0f));
}
#endif /* LH_REAL_ENABLED */

TEST(xpt_ibm, refuses_a_null_cell)
{
    LH_EXPECT_DEATH(lh_xpt_ibm_is_missing(nullptr));
#if LH_REAL_ENABLED
    LH_EXPECT_DEATH(lh_xpt_ibm_get_value(nullptr));
#endif /* LH_REAL_ENABLED */
}
