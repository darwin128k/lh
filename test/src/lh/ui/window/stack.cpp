#include <lh/ui/button.h>
#include <lh/ui/scene.h>
#include <lh/ui/window/stack.h>

#include <gtest/gtest.h>

TEST(lh_ui_window_stack, activation_raises_window_and_scopes_focus_until_close)
{
    lh_ui_rect_t bounds, button_bounds;
    lh_ui_window_stack_t stack;
    lh_ui_window_t first, second;
    lh_ui_button_t first_button, second_button;
    lh_ui_scene_t scene;

    lh_ui_rect_set(&bounds, 0, 0, 80, 60);
    lh_ui_rect_set(&button_bounds, 0, 0, 20, 8);
    lh_ui_window_stack_init(&stack, &bounds);
    lh_ui_window_init(&first, &bounds, "FIRST", 5, nullptr, 1, 8, 0);
    lh_ui_window_init(&second, &bounds, "SECOND", 6, nullptr, 1, 8, 0);
    lh_ui_button_init(&first_button, &button_bounds, "OK", 2, nullptr);
    lh_ui_button_init(&second_button, &button_bounds, "OK", 2, nullptr);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_window_get_object_mut(&first),
                                           lh_ui_button_get_object_mut(&first_button)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_window_get_object_mut(&second),
                                           lh_ui_button_get_object_mut(&second_button)));
    ASSERT_TRUE(lh_ui_window_stack_try_add(&stack, &first));
    ASSERT_TRUE(lh_ui_window_stack_try_add(&stack, &second));
    lh_ui_scene_init(&scene, lh_ui_window_stack_get_object_mut(&stack));

    ASSERT_TRUE(lh_ui_window_stack_try_activate(&stack, &scene, &first));
    EXPECT_EQ(lh_ui_window_stack_get_active(&stack), &first);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object_mut(&first_button));
    EXPECT_EQ(lh_ui_object_get_first_child(lh_ui_window_stack_get_object_mut(&stack)),
              lh_ui_window_get_object_mut(&second));
    EXPECT_FALSE(lh_ui_scene_try_set_focus(&scene, lh_ui_button_get_object_mut(&second_button)));

    ASSERT_TRUE(lh_ui_window_stack_try_activate(&stack, &scene, &second));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object_mut(&second_button));
    EXPECT_EQ(lh_ui_object_get_first_child(lh_ui_window_stack_get_object_mut(&stack)),
              lh_ui_window_get_object_mut(&first));

    ASSERT_TRUE(lh_ui_window_stack_try_close_active(&stack, &scene));
    EXPECT_EQ(lh_ui_window_stack_get_active(&stack), &first);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object_mut(&first_button));
    EXPECT_EQ(lh_ui_object_get_parent(lh_ui_window_get_object_mut(&second)), nullptr);

    ASSERT_TRUE(lh_ui_window_stack_try_close_active(&stack, &scene));
    EXPECT_EQ(lh_ui_window_stack_get_active(&stack), nullptr);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), nullptr);
    EXPECT_FALSE(lh_ui_window_stack_try_close_active(&stack, &scene));
}

TEST(lh_ui_window_stack, close_control_removes_active_window_and_restores_previous)
{
    lh_ui_rect_t stack_bounds, first_bounds, second_bounds;
    lh_ui_window_stack_t stack;
    lh_ui_window_t first, second;
    lh_ui_scene_t scene;

    lh_ui_rect_set(&stack_bounds, 0, 0, 160, 96);
    lh_ui_rect_set(&first_bounds, 0, 0, 72, 48);
    lh_ui_rect_set(&second_bounds, 40, 20, 80, 48);
    lh_ui_window_stack_init(&stack, &stack_bounds);
    lh_ui_window_init(&first, &first_bounds, "FIRST", 5, nullptr, 1, 8, 0);
    lh_ui_window_init(&second, &second_bounds, "SECOND", 6, nullptr, 1, 8, 0);
    ASSERT_TRUE(lh_ui_window_stack_try_add(&stack, &first));
    ASSERT_TRUE(lh_ui_window_stack_try_add(&stack, &second));
    lh_ui_scene_init(&scene, lh_ui_window_stack_get_object_mut(&stack));
    ASSERT_TRUE(lh_ui_window_stack_try_activate(&stack, &scene, &first));
    ASSERT_TRUE(lh_ui_window_stack_try_activate(&stack, &scene, &second));
    lh_ui_window_change_close_callback(&second, lh_ui_window_stack_close_active_callback, &stack);

    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_DOWN, 115, 25));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_UP, 115, 25));

    EXPECT_EQ(lh_ui_window_stack_get_active(&stack), &first);
    EXPECT_EQ(lh_ui_object_get_parent(lh_ui_window_get_object_mut(&second)), nullptr);
    EXPECT_EQ(lh_ui_scene_get_focus_scope(&scene), lh_ui_window_get_object_mut(&first));
}
