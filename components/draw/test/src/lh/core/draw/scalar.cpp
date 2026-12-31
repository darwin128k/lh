/**
 * @file scalar.cpp
 * @brief One coordinate of the drawing format: s16, little-endian.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/scalar.h>

TEST(draw_scalar, the_s16_range_is_packable_and_nothing_past_it)
{
    EXPECT_TRUE(lh_draw_scalar_is_packable(0));
    EXPECT_TRUE(lh_draw_scalar_is_packable(-32768));
    EXPECT_TRUE(lh_draw_scalar_is_packable(32767));
    EXPECT_FALSE(lh_draw_scalar_is_packable(-32769));
    EXPECT_FALSE(lh_draw_scalar_is_packable(32768));
}

TEST(draw_scalar, packs_little_endian_on_every_cpu)
{
    lh_byte_t out[2];

    lh_draw_scalar_pack(0x1234, out);
    EXPECT_EQ(out[0], 0x34);
    EXPECT_EQ(out[1], 0x12);
    lh_draw_scalar_pack(-2, out);
    EXPECT_EQ(out[0], 0xFE);
    EXPECT_EQ(out[1], 0xFF);
    lh_draw_scalar_pack(-32768, out);
    EXPECT_EQ(out[0], 0x00);
    EXPECT_EQ(out[1], 0x80);
}

TEST(draw_scalar, unpack_sign_extends_and_round_trips)
{
    const lh_byte_t minus_one[] = {0xFF, 0xFF};
    const lh_byte_t max[] = {0xFF, 0x7F};
    EXPECT_EQ(lh_draw_scalar_unpack(minus_one), -1);
    EXPECT_EQ(lh_draw_scalar_unpack(max), 32767);

    for (const lh_math_scalar_t value : {-32768, -300, -1, 0, 1, 255, 256, 32767})
    {
        lh_byte_t out[2];
        lh_draw_scalar_pack(value, out);
        EXPECT_EQ(lh_draw_scalar_unpack(out), value);
    }
}
