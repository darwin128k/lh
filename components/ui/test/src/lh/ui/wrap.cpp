/**
 * @file wrap.cpp
 * @brief Tests for the OS-free wrapping flow layout.
 */

#include <gtest/gtest.h>

#include <lh/core/math/rect.h>
#include <lh/ui/button.h>
#include <lh/ui/widget.h>
#include <lh/ui/wrap.h>

namespace
{

lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t result;
    lh_math_rect_init(&result, x, y, w, h);
    return result;
}

} // namespace

TEST(ui_wrap, wraps_items_onto_next_row_when_width_exceeded)
{
    const lh_math_rect_t r_item = rect(0, 0, 40, 15);
    lh_ui_button_t btns[3];
    lh_ui_widget_t items[3];
    for (int i = 0; i < 3; ++i)
    {
        lh_ui_button_init(&btns[i], &r_item, 1U, 2U, 3U);
        lh_ui_widget_init(&items[i], lh_ui_button_get_widget_api(), &btns[i]);
    }

    lh_ui_wrap_t wrap;
    lh_ui_wrap_init(&wrap, 4, 6, 8);

    /* inner_w = 100 - 8 = 92. Item0 (40) + gap (6) + Item1 (40) = 86 <= 92;
       Item2 (40) wraps to row 2. */
    lh_math_size_t avail;
    lh_math_size_init(&avail, 100, 100);
    lh_math_size_t desired;
    lh_ui_wrap_measure(&wrap, items, 3U, &avail, &desired);
    /* width = 86 + 8 = 94, height = 15 + 8 + 15 + 8 = 46. */
    EXPECT_EQ(lh_math_size_get_width(&desired), 94);
    EXPECT_EQ(lh_math_size_get_height(&desired), 46);

    const lh_math_rect_t bounds = rect(10, 20, 100, 80);
    lh_ui_wrap_arrange(&wrap, items, 3U, &bounds);

    EXPECT_EQ(lh_math_rect_get_x(lh_ui_button_get_rect(&btns[0])), 14);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_button_get_rect(&btns[0])), 24);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_button_get_rect(&btns[1])), 60);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_button_get_rect(&btns[1])), 24);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_button_get_rect(&btns[2])), 14);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_button_get_rect(&btns[2])), 47);
}
