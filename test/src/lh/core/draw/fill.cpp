/**
 * @file fill.cpp
 * @brief One fill as the machine hands it to a backend.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/fill.h>

TEST(draw_fill, keeps_a_rectangle_and_a_colour)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, 1, 2, 3, 4);
    lh_draw_fill_t fill;
    lh_draw_fill_init(&fill, &r, 0x11223344U);

    EXPECT_TRUE(lh_math_rect_eq(lh_draw_fill_get_rect(&fill), &r));
    EXPECT_EQ(lh_draw_fill_get_color(&fill), 0x11223344u);

    lh_math_rect_set_x(lh_draw_fill_get_rect_mut(&fill), 9);
    lh_draw_fill_set_color(&fill, 7U);
    EXPECT_EQ(lh_math_rect_get_x(lh_draw_fill_get_rect(&fill)), 9);
    EXPECT_EQ(lh_draw_fill_get_color(&fill), 7u);
}
