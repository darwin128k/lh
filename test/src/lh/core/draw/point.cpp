/**
 * @file point.cpp
 * @brief One point of the drawing format: x, then y.
 */

#include <gtest/gtest.h>

#include <vector>

#include <lh/core/draw/point.h>

TEST(draw_point, packs_x_then_y)
{
    lh_math_point_t point;
    lh_math_point_init(&point, 1, -1);
    lh_byte_t out[LH_DRAW_POINT_PACKED_SIZE];
    lh_draw_point_pack(&point, out);

    EXPECT_EQ(std::vector<lh_byte_t>(out, out + sizeof(out)),
              (std::vector<lh_byte_t>{0x01, 0x00, 0xFF, 0xFF}));

    lh_math_point_t back;
    lh_draw_point_unpack(&back, out);
    EXPECT_EQ(lh_math_point_get_x(&back), 1);
    EXPECT_EQ(lh_math_point_get_y(&back), -1);
}

TEST(draw_point, is_packable_only_when_both_coordinates_are)
{
    lh_math_point_t point;
    lh_math_point_init(&point, 32767, -32768);
    EXPECT_TRUE(lh_draw_point_is_packable(&point));
    lh_math_point_init(&point, 32768, 0);
    EXPECT_FALSE(lh_draw_point_is_packable(&point));
    lh_math_point_init(&point, 0, -32769);
    EXPECT_FALSE(lh_draw_point_is_packable(&point));
}
