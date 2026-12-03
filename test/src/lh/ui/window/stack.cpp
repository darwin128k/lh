#include <lh/ui/button.h>
#include <lh/ui/linear/layout.h>
#include <lh/ui/scene.h>
#include <lh/ui/window/stack.h>

#include <gtest/gtest.h>

namespace
{

/* What a close button needs to close the active window: the stack and its scene. */
struct closer
{
    lh_ui_window_stack_t *stack;
    lh_ui_scene_t *scene;
};

void
close_active(void *context, lh_ui_button_t *)
{
    auto *self = static_cast<closer *>(context);

    lh_ui_window_stack_try_close_active(self->stack, self->scene);
}

} // namespace

/* Windows are any objects -- here columns holding a button each. */
TEST(lh_ui_window_stack, activation_raises_window_and_scopes_focus_until_close)
{
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 80, 60);
    lh_math_rect_t button_bounds;
    lh_math_rect_init(&button_bounds, 0, 0, 20, 8);
    lh_ui_window_stack_t stack;
    lh_ui_window_stack_init(&stack, &bounds);
    lh_ui_linear_layout_t first;
    lh_ui_linear_layout_init(&first, &bounds, LH_UI_LAYOUT_COLUMN, 0);
    lh_ui_linear_layout_t second;
    lh_ui_linear_layout_init(&second, &bounds, LH_UI_LAYOUT_COLUMN, 0);
    lh_ui_button_t first_button;
    lh_ui_button_init(&first_button, &button_bounds, "OK", 2, nullptr);
    lh_ui_button_t second_button;
    lh_ui_button_init(&second_button, &button_bounds, "OK", 2, nullptr);
    lh_ui_object_t *first_window = lh_ui_linear_layout_get_object_mut(&first);
    lh_ui_object_t *second_window = lh_ui_linear_layout_get_object_mut(&second);
    ASSERT_TRUE(
        lh_ui_object_try_add_child(first_window, lh_ui_button_get_object_mut(&first_button)));
    ASSERT_TRUE(
        lh_ui_object_try_add_child(second_window, lh_ui_button_get_object_mut(&second_button)));
    ASSERT_TRUE(lh_ui_window_stack_try_add(&stack, first_window));
    ASSERT_TRUE(lh_ui_window_stack_try_add(&stack, second_window));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_window_stack_get_object_mut(&stack));

    ASSERT_TRUE(lh_ui_window_stack_try_activate(&stack, &scene, first_window));
    EXPECT_EQ(lh_ui_window_stack_get_active(&stack), first_window);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object_mut(&first_button));
    EXPECT_EQ(lh_ui_object_get_first_child(lh_ui_window_stack_get_object_mut(&stack)),
              second_window);
    EXPECT_FALSE(lh_ui_scene_try_set_focus(&scene, lh_ui_button_get_object_mut(&second_button)));

    ASSERT_TRUE(lh_ui_window_stack_try_activate(&stack, &scene, second_window));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object_mut(&second_button));
    EXPECT_EQ(lh_ui_object_get_first_child(lh_ui_window_stack_get_object_mut(&stack)),
              first_window);

    ASSERT_TRUE(lh_ui_window_stack_try_close_active(&stack, &scene));
    EXPECT_EQ(lh_ui_window_stack_get_active(&stack), first_window);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object_mut(&first_button));
    EXPECT_EQ(lh_ui_object_get_parent(second_window), nullptr);

    ASSERT_TRUE(lh_ui_window_stack_try_close_active(&stack, &scene));
    EXPECT_EQ(lh_ui_window_stack_get_active(&stack), nullptr);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), nullptr);
    EXPECT_FALSE(lh_ui_window_stack_try_close_active(&stack, &scene));
}

/* Closing is a button the window holds, bound by the caller to the stack: a click on
   it removes the active window and activates the one under it. */
TEST(lh_ui_window_stack, a_close_button_removes_the_active_window_and_restores_the_previous)
{
    lh_math_rect_t stack_bounds;
    lh_math_rect_init(&stack_bounds, 0, 0, 160, 96);
    lh_math_rect_t first_bounds;
    lh_math_rect_init(&first_bounds, 0, 0, 72, 48);
    lh_math_rect_t second_bounds;
    lh_math_rect_init(&second_bounds, 40, 20, 80, 48);
    lh_math_rect_t close_bounds;
    lh_math_rect_init(&close_bounds, 0, 0, 8, 8);
    lh_ui_window_stack_t stack;
    lh_ui_window_stack_init(&stack, &stack_bounds);
    lh_ui_linear_layout_t first;
    lh_ui_linear_layout_init(&first, &first_bounds, LH_UI_LAYOUT_COLUMN, 0);
    lh_ui_linear_layout_t second;
    lh_ui_linear_layout_init(&second, &second_bounds, LH_UI_LAYOUT_COLUMN, 0);
    lh_ui_linear_layout_change_alignment(&second, LH_UI_LAYOUT_ALIGN_END);
    lh_ui_button_t close;
    lh_ui_button_init(&close, &close_bounds, "X", 1, nullptr);
    lh_ui_object_set_preferred_size(lh_ui_button_get_object_mut(&close), 8, 8);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&second),
                                           lh_ui_button_get_object_mut(&close)));
    lh_ui_object_t *first_window = lh_ui_linear_layout_get_object_mut(&first);
    lh_ui_object_t *second_window = lh_ui_linear_layout_get_object_mut(&second);
    ASSERT_TRUE(lh_ui_window_stack_try_add(&stack, first_window));
    ASSERT_TRUE(lh_ui_window_stack_try_add(&stack, second_window));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_window_stack_get_object_mut(&stack));
    lh_ui_scene_layout(&scene);
    closer state{&stack, &scene};
    lh_ui_button_set_activate(&close, close_active, &state);
    ASSERT_TRUE(lh_ui_window_stack_try_activate(&stack, &scene, first_window));
    ASSERT_TRUE(lh_ui_window_stack_try_activate(&stack, &scene, second_window));

    /* The close button sits at the top right of the second window: 112 .. 120. */
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_DOWN, 115, 23));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_UP, 115, 23));

    EXPECT_EQ(lh_ui_window_stack_get_active(&stack), first_window);
    EXPECT_EQ(lh_ui_object_get_parent(second_window), nullptr);
    EXPECT_EQ(lh_ui_scene_get_focus_scope(&scene), first_window);
}
