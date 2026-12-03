/**
 * @file grip.cpp
 * @brief Tests for `lh/ui/resize/grip.h`: a drag on the grip resizes its target,
 *        never below the minimum, and the grip draws its three dots.
 */

#include <lh/ui/painter/soft.h>
#include <lh/ui/resize/grip.h>

#include <gtest/gtest.h>

#include <vector>

namespace
{

lh_math_rect_t
rect(int x, int y, int width, int height)
{
    lh_math_rect_t out;

    lh_math_rect_init(&out, static_cast<lh_s16_t>(x), static_cast<lh_s16_t>(y),
                   static_cast<lh_u16_t>(width), static_cast<lh_u16_t>(height));
    return out;
}

} // namespace

/* The grip in the bottom-right corner of the object it resizes: a drag grows the
   object by as much as the pointer moved, a drag back stops at the minimum, up ends
   the resize. */
TEST(lh_ui_resize_grip, a_drag_resizes_the_target_down_to_its_minimum)
{
    const lh_math_rect_t screen = rect(0, 0, 200, 200);
    const lh_math_rect_t window_bounds = rect(10, 10, 80, 48);
    const lh_math_rect_t grip_bounds = rect(72, 40, 8, 8);
    lh_ui_object_t root;
    lh_ui_object_init(&root, &screen);
    lh_ui_object_t window;
    lh_ui_object_init(&window, &window_bounds);
    lh_ui_resize_grip_t grip;
    lh_ui_resize_grip_init(&grip, &grip_bounds, &window);
    lh_ui_resize_grip_set_minimum_size(&grip, 40, 24);
    EXPECT_EQ(lh_ui_object_get_preferred_width(lh_ui_resize_grip_get_object_mut(&grip)), 8);
    ASSERT_TRUE(lh_ui_object_try_add_child(&window, lh_ui_resize_grip_get_object_mut(&grip)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &window));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, &root);

    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_DOWN, 86, 54));
    EXPECT_TRUE(lh_ui_resize_grip_is_resizing(&grip));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_MOVE, 98, 68));
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&window)), 92);
    EXPECT_EQ(lh_math_rect_get_height(lh_ui_object_get_bounds(&window)), 62);
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_MOVE, 0, 0));
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&window)), 40);
    EXPECT_EQ(lh_math_rect_get_height(lh_ui_object_get_bounds(&window)), 24);
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_UP, 0, 0));
    EXPECT_FALSE(lh_ui_resize_grip_is_resizing(&grip));
}

TEST(lh_ui_resize_grip, the_minimum_is_at_least_one_pixel)
{
    const lh_math_rect_t bounds = rect(0, 0, 8, 8);
    lh_ui_resize_grip_t grip;
    lh_ui_resize_grip_init(&grip, &bounds, nullptr);

    EXPECT_EQ(lh_ui_resize_grip_get_minimum_width(&grip), 1);
    lh_ui_resize_grip_set_minimum_size(&grip, 0, 0);
    EXPECT_EQ(lh_ui_resize_grip_get_minimum_width(&grip), 1);
    EXPECT_EQ(lh_ui_resize_grip_get_minimum_height(&grip), 1);
}

/* Three 2 by 2 dots in the foreground, stepping up from the bottom-right corner; the
   background of the grip's box under them. */
TEST(lh_ui_resize_grip, paints_three_dots_in_its_corner)
{
    std::vector<lh_u32_t> pixels(8U * 8U, 0xFF000000U);
    lh_ui_painter_soft_t soft{};
    lh_ui_painter_t painter{};
    lh_ui_painter_soft_init(&soft, pixels.data(), 8U, 8U, 8U);
    lh_ui_painter_soft_bind(&soft, &painter);
    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFU, 0x202020FFU);
    const lh_math_rect_t bounds = rect(0, 0, 8, 8);
    lh_ui_resize_grip_t grip;
    lh_ui_resize_grip_init(&grip, &bounds, nullptr);
    lh_ui_object_change_style(lh_ui_resize_grip_get_object_mut(&grip), &style);

    lh_ui_resize_grip_paint(lh_ui_resize_grip_get_object_mut(&grip), &painter, &bounds,
                            lh_bool_false);
    EXPECT_EQ(pixels[5U * 8U + 1U], 0xFFFFFFFFU);
    EXPECT_EQ(pixels[3U * 8U + 3U], 0xFFFFFFFFU);
    EXPECT_EQ(pixels[1U * 8U + 5U], 0xFFFFFFFFU);
    EXPECT_EQ(pixels[0], 0xFF202020U);
    EXPECT_EQ(pixels[7U * 8U + 7U], 0xFF202020U);
}
