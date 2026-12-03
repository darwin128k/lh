/**
 * @file handle.cpp
 * @brief Tests for `lh/ui/drag/handle.h`: a drag on the handle moves its target, a
 *        press on a button inside it stays the button's.
 */

#include <lh/ui/button.h>
#include <lh/ui/drag/handle.h>
#include <lh/ui/label.h>
#include <lh/ui/linear/layout.h>

#include <gtest/gtest.h>

namespace
{

int g_activations;

void
count_activation(void *, lh_ui_button_t *)
{
    ++g_activations;
}

lh_math_rect_t
rect(int x, int y, int width, int height)
{
    lh_math_rect_t out;

    lh_math_rect_init(&out, static_cast<lh_s16_t>(x), static_cast<lh_s16_t>(y),
                   static_cast<lh_u16_t>(width), static_cast<lh_u16_t>(height));
    return out;
}

} // namespace

/* A window built of parts: a column (the target) holding a handle (the title bar)
   that holds a row of a label and a close button. Dragging the label's part of the
   handle moves the column; a press on the button activates it and moves nothing. */
TEST(lh_ui_drag_handle, a_drag_moves_the_target_and_a_button_inside_stays_a_button)
{
    const lh_math_rect_t screen = rect(0, 0, 200, 120);
    const lh_math_rect_t window_bounds = rect(20, 10, 100, 60);
    const lh_math_rect_t bar_bounds = rect(0, 0, 100, 10);
    const lh_math_rect_t label_bounds = rect(0, 0, 80, 10);
    const lh_math_rect_t close_bounds = rect(0, 0, 10, 10);
    lh_ui_object_t root;
    lh_ui_object_init(&root, &screen);
    lh_ui_linear_layout_t window;
    lh_ui_linear_layout_init(&window, &window_bounds, LH_UI_LAYOUT_COLUMN, 0);
    lh_ui_linear_layout_change_alignment(&window, LH_UI_LAYOUT_ALIGN_STRETCH);
    lh_ui_drag_handle_t handle;
    lh_ui_drag_handle_init(&handle, &bar_bounds, lh_ui_linear_layout_get_object_mut(&window));
    lh_ui_object_set_preferred_size(lh_ui_drag_handle_get_object_mut(&handle), 100, 10);
    lh_ui_linear_layout_t row;
    lh_ui_linear_layout_init(&row, &bar_bounds, LH_UI_LAYOUT_ROW, 0);
    lh_ui_label_t title;
    lh_ui_label_init(&title, &label_bounds, "TOOLS", 5, nullptr);
    lh_ui_object_set_preferred_size(lh_ui_label_get_object_mut(&title), 80, 10);
    lh_ui_button_t close;
    lh_ui_button_init(&close, &close_bounds, "X", 1, nullptr);
    lh_ui_object_set_preferred_size(lh_ui_button_get_object_mut(&close), 10, 10);
    lh_ui_button_set_activate(&close, count_activation, nullptr);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&row),
                                           lh_ui_label_get_object_mut(&title)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&row),
                                           lh_ui_button_get_object_mut(&close)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_drag_handle_get_object_mut(&handle),
                                           lh_ui_linear_layout_get_object_mut(&row)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&window),
                                           lh_ui_drag_handle_get_object_mut(&handle)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_linear_layout_get_object_mut(&window)));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, &root);
    lh_ui_scene_layout(&scene);

    /* The handle's row fills it: the close button sits at its right end. */
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(lh_ui_button_get_object_mut(&close))), 80);

    /* On the title: a drag, the window follows the pointer. */
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_DOWN, 30, 14));
    EXPECT_TRUE(lh_ui_drag_handle_is_dragging(&handle));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_MOVE, 37, 19));
    const lh_math_rect_t *moved =
        lh_ui_object_get_bounds(lh_ui_linear_layout_get_object_mut(&window));
    EXPECT_EQ(lh_math_rect_get_x(moved), 27);
    EXPECT_EQ(lh_math_rect_get_y(moved), 15);
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_UP, 37, 19));
    EXPECT_FALSE(lh_ui_drag_handle_is_dragging(&handle));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_MOVE, 60, 60));
    EXPECT_EQ(lh_math_rect_get_x(moved), 27);

    /* On the close button (now at 27 + 80 .. 27 + 90): a click, no drag. */
    g_activations = 0;
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_DOWN, 110, 18));
    EXPECT_FALSE(lh_ui_drag_handle_is_dragging(&handle));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_UP, 110, 18));
    EXPECT_EQ(g_activations, 1);
    EXPECT_EQ(lh_math_rect_get_x(moved), 27);
}

TEST(lh_ui_drag_handle, a_handle_with_no_target_takes_no_press)
{
    const lh_math_rect_t bounds = rect(0, 0, 20, 10);
    lh_ui_drag_handle_t handle;
    lh_ui_drag_handle_init(&handle, &bounds, nullptr);
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_drag_handle_get_object_mut(&handle));

    lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_DOWN, 5, 5);
    EXPECT_FALSE(lh_ui_drag_handle_is_dragging(&handle));
    EXPECT_EQ(lh_ui_drag_handle_get_target_mut(&handle), nullptr);
}

/* The move itself: by the given amount, each coordinate stopping at the ends of the
   16-bit range. */
TEST(lh_ui_drag_handle, moving_the_target_stops_at_the_ends_of_the_range)
{
    const lh_math_rect_t bounds = rect(0, 0, 20, 10);
    const lh_math_rect_t target_bounds = rect(32760, -32760, 5, 5);
    lh_ui_object_t target;
    lh_ui_object_init(&target, &target_bounds);
    lh_ui_drag_handle_t handle;
    lh_ui_drag_handle_init(&handle, &bounds, &target);

    lh_ui_drag_handle_move_target(&handle, 100, -100);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&target)), 32767);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&target)), -32768);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&target)), 5);
}
