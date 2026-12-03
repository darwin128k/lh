/**
 * @file rect.cpp
 * @brief One rectangle of the drawing format: x, y, width, height.
 */

#include <gtest/gtest.h>

#include <vector>

#include <lh/core/draw/rect.h>

TEST(draw_rect, packs_origin_then_size)
{
    lh_math_rect_t rect;
    lh_math_rect_init(&rect, 1, 2, 300, -4);
    lh_byte_t out[LH_DRAW_RECT_PACKED_SIZE];
    lh_draw_rect_pack(&rect, out);

    EXPECT_EQ(std::vector<lh_byte_t>(out, out + sizeof(out)),
              (std::vector<lh_byte_t>{0x01, 0x00, 0x02, 0x00, 0x2C, 0x01, 0xFC, 0xFF}));

    lh_math_rect_t back;
    lh_draw_rect_unpack(&back, out);
    EXPECT_TRUE(lh_math_rect_eq(&back, &rect));
}

TEST(draw_rect, is_packable_only_when_origin_and_size_are)
{
    lh_math_rect_t rect;
    lh_math_rect_init(&rect, -32768, 0, 32767, 1);
    EXPECT_TRUE(lh_draw_rect_is_packable(&rect));
    lh_math_rect_init(&rect, 0, 0, 40000, 1);
    EXPECT_FALSE(lh_draw_rect_is_packable(&rect));
    lh_math_rect_init(&rect, 0, -40000, 1, 1);
    EXPECT_FALSE(lh_draw_rect_is_packable(&rect));
}
