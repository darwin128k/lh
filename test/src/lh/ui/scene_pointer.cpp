#include <lh/ui/button.h>
#include <lh/ui/scene.h>

#include <gtest/gtest.h>

namespace
{
void
pointer_activate(void *context, lh_ui_button_t *)
{
    ++*static_cast<int *>(context);
}

int intercepted_cancels;

lh_bool_t
observe_pointer_interception(lh_ui_scene_t *, lh_ui_object_t *, lh_ui_object_t *, lh_u8_t,
                             lh_ui_pointer_action_t action, lh_s16_t, lh_s16_t)
{
    if (action == LH_UI_POINTER_CANCEL)
    {
        ++intercepted_cancels;
    }
    return lh_bool_false;
}

lh_bool_t
capture_pointer_move(lh_ui_scene_t *, lh_ui_object_t *, lh_ui_object_t *, lh_u8_t,
                     lh_ui_pointer_action_t action, lh_s16_t, lh_s16_t)
{
    return action == LH_UI_POINTER_MOVE;
}

const lh_ui_object_class_t interceptor_class{
    nullptr, nullptr, nullptr, nullptr, nullptr, observe_pointer_interception, nullptr};
const lh_ui_object_class_t capture_move_class{
    nullptr, nullptr, nullptr, nullptr, nullptr, capture_pointer_move, nullptr};
} // namespace

TEST(lh_ui_scene, pointer_capture_targets_topmost_object_and_activates_on_release)
{
    lh_ui_object_t root;
    lh_ui_button_t first, second;
    lh_ui_scene_t scene;
    lh_math_rect_t root_bounds, first_bounds, second_bounds;
    int first_count = 0;
    int second_count = 0;

    lh_math_rect_init(&root_bounds, 0, 0, 64, 48);
    lh_math_rect_init(&first_bounds, 10, 10, 30, 20);
    lh_math_rect_init(&second_bounds, 20, 10, 30, 20);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_button_init(&first, &first_bounds, "ONE", 3, nullptr);
    lh_ui_button_init(&second, &second_bounds, "TWO", 3, nullptr);
    lh_ui_button_set_activate(&first, pointer_activate, &first_count);
    lh_ui_button_set_activate(&second, pointer_activate, &second_count);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_button_get_object_mut(&first)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_button_get_object_mut(&second)));
    lh_ui_scene_init(&scene, &root);

    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 3, LH_UI_POINTER_DOWN, 25, 15));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object_mut(&second));
    EXPECT_TRUE(lh_ui_object_is_pressed(lh_ui_button_get_object_mut(&second)));
    EXPECT_FALSE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_UP, 25, 15));
    EXPECT_EQ(second_count, 0);
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 3, LH_UI_POINTER_UP, 25, 15));
    EXPECT_FALSE(lh_ui_object_is_pressed(lh_ui_button_get_object_mut(&second)));
    EXPECT_EQ(first_count, 0);
    EXPECT_EQ(second_count, 1);
}

TEST(lh_ui_scene, pointer_release_outside_or_cancel_does_not_activate)
{
    lh_ui_object_t root;
    lh_ui_button_t button;
    lh_ui_scene_t scene;
    lh_math_rect_t root_bounds, button_bounds;
    int count = 0;

    lh_math_rect_init(&root_bounds, 0, 0, 64, 48);
    lh_math_rect_init(&button_bounds, 10, 10, 20, 10);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_button_init(&button, &button_bounds, "OK", 2, nullptr);
    lh_ui_button_set_activate(&button, pointer_activate, &count);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_button_get_object_mut(&button)));
    lh_ui_scene_init(&scene, &root);

    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_DOWN, 12, 12));
    EXPECT_TRUE(lh_ui_object_is_pressed(lh_ui_button_get_object_mut(&button)));
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_UP, 40, 40));
    EXPECT_FALSE(lh_ui_object_is_pressed(lh_ui_button_get_object_mut(&button)));
    EXPECT_EQ(count, 0);
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_DOWN, 12, 12));
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_CANCEL, 12, 12));
    EXPECT_FALSE(lh_ui_object_is_pressed(lh_ui_button_get_object_mut(&button)));
    EXPECT_EQ(count, 0);
}

TEST(lh_ui_scene, multiple_pointers_keep_a_shared_target_pressed_until_the_last_release)
{
    lh_ui_object_t root;
    lh_ui_button_t button;
    lh_ui_scene_t scene;
    lh_math_rect_t root_bounds, button_bounds;
    lh_math_rect_init(&root_bounds, 0, 0, 64, 32);
    lh_math_rect_init(&button_bounds, 4, 4, 24, 16);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_button_init(&button, &button_bounds, "OK", 2, nullptr);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_button_get_object_mut(&button)));
    lh_ui_scene_init(&scene, &root);

    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_DOWN, 8, 8));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_DOWN, 10, 8));
    ASSERT_TRUE(lh_ui_object_is_pressed(lh_ui_button_get_object_mut(&button)));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_CANCEL, 8, 8));
    EXPECT_TRUE(lh_ui_object_is_pressed(lh_ui_button_get_object_mut(&button)));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_UP, 10, 8));
    EXPECT_FALSE(lh_ui_object_is_pressed(lh_ui_button_get_object_mut(&button)));
}

TEST(lh_ui_scene, pointer_press_visual_tracks_leave_and_return)
{
    lh_ui_object_t root;
    lh_ui_button_t button;
    lh_ui_scene_t scene;
    lh_math_rect_t root_bounds, button_bounds;
    lh_math_rect_init(&root_bounds, 0, 0, 64, 32);
    lh_math_rect_init(&button_bounds, 4, 4, 24, 16);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_button_init(&button, &button_bounds, "OK", 2, nullptr);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_button_get_object_mut(&button)));
    lh_ui_scene_init(&scene, &root);

    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_DOWN, 8, 8));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_MOVE, 40, 24));
    EXPECT_FALSE(lh_ui_object_is_pressed(lh_ui_button_get_object_mut(&button)));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_MOVE, 8, 8));
    EXPECT_TRUE(lh_ui_object_is_pressed(lh_ui_button_get_object_mut(&button)));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_UP, 8, 8));
    EXPECT_FALSE(lh_ui_object_is_pressed(lh_ui_button_get_object_mut(&button)));
}

TEST(lh_ui_scene, ancestor_drag_capture_clears_the_child_pressed_state)
{
    lh_ui_object_t root;
    lh_ui_button_t button;
    lh_ui_scene_t scene;
    lh_math_rect_t root_bounds, button_bounds;
    lh_math_rect_init(&root_bounds, 0, 0, 64, 32);
    lh_math_rect_init(&button_bounds, 4, 4, 24, 16);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_object_set_class(&root, &capture_move_class);
    lh_ui_button_init(&button, &button_bounds, "OK", 2, nullptr);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_button_get_object_mut(&button)));
    lh_ui_scene_init(&scene, &root);

    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_DOWN, 8, 8));
    ASSERT_TRUE(lh_ui_object_is_pressed(lh_ui_button_get_object_mut(&button)));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_MOVE, 9, 8));
    EXPECT_FALSE(lh_ui_object_is_pressed(lh_ui_button_get_object_mut(&button)));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_CANCEL, 9, 8));
}

TEST(lh_ui_scene, disabled_pointer_target_cancels_ancestor_interceptors)
{
    lh_ui_object_t root;
    lh_ui_button_t button;
    lh_ui_scene_t scene;
    lh_math_rect_t root_bounds, button_bounds;
    lh_math_rect_init(&root_bounds, 0, 0, 64, 48);
    lh_math_rect_init(&button_bounds, 8, 8, 24, 16);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_object_set_class(&root, &interceptor_class);
    lh_ui_button_init(&button, &button_bounds, "OK", 2, nullptr);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_button_get_object_mut(&button)));
    lh_ui_scene_init(&scene, &root);
    intercepted_cancels = 0;

    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 5, LH_UI_POINTER_DOWN, 12, 12));
    lh_ui_object_set_enabled(lh_ui_button_get_object_mut(&button), lh_bool_false);
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 5, LH_UI_POINTER_MOVE, 20, 12));
    EXPECT_EQ(intercepted_cancels, 1);

    lh_ui_object_set_enabled(lh_ui_button_get_object_mut(&button), lh_bool_true);
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 5, LH_UI_POINTER_DOWN, 12, 12));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 5, LH_UI_POINTER_CANCEL, 12, 12));
    EXPECT_EQ(intercepted_cancels, 2);
}

TEST(lh_ui_scene, tracks_two_pointer_captures_independently)
{
    lh_ui_object_t root;
    lh_ui_button_t first, second;
    lh_ui_scene_t scene;
    lh_math_rect_t root_bounds, first_bounds, second_bounds;
    int first_count = 0;
    int second_count = 0;
    lh_math_rect_init(&root_bounds, 0, 0, 64, 32);
    lh_math_rect_init(&first_bounds, 4, 4, 20, 16);
    lh_math_rect_init(&second_bounds, 36, 4, 20, 16);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_button_init(&first, &first_bounds, "ONE", 3, nullptr);
    lh_ui_button_init(&second, &second_bounds, "TWO", 3, nullptr);
    lh_ui_button_set_activate(&first, pointer_activate, &first_count);
    lh_ui_button_set_activate(&second, pointer_activate, &second_count);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_button_get_object_mut(&first)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_button_get_object_mut(&second)));
    lh_ui_scene_init(&scene, &root);

    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 4, LH_UI_POINTER_DOWN, 8, 8));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 9, LH_UI_POINTER_DOWN, 40, 8));
    EXPECT_FALSE(lh_ui_scene_try_pointer_event(&scene, 7, LH_UI_POINTER_DOWN, 8, 8));
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 9, LH_UI_POINTER_UP, 40, 8));
    EXPECT_EQ(first_count, 0);
    EXPECT_EQ(second_count, 1);
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 4, LH_UI_POINTER_UP, 30, 28));
    EXPECT_EQ(first_count, 0);
    EXPECT_EQ(second_count, 1);
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 7, LH_UI_POINTER_DOWN, 8, 8));
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 7, LH_UI_POINTER_CANCEL, 8, 8));
}

TEST(lh_ui_scene, pointer_move_updates_hover_target_and_clears_the_previous_object)
{
    lh_ui_object_t root;
    lh_ui_button_t button;
    lh_ui_scene_t scene;
    lh_math_rect_t root_bounds, button_bounds;

    lh_math_rect_init(&root_bounds, 0, 0, 64, 32);
    lh_math_rect_init(&button_bounds, 8, 8, 20, 12);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_button_init(&button, &button_bounds, "HOVER", 5, nullptr);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_button_get_object_mut(&button)));
    lh_ui_scene_init(&scene, &root);

    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_MOVE, 12, 12));
    EXPECT_EQ(lh_ui_scene_get_hovered(&scene), lh_ui_button_get_object_mut(&button));
    EXPECT_TRUE(lh_ui_object_is_hovered(lh_ui_button_get_object_mut(&button)));

    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_MOVE, 40, 24));
    EXPECT_EQ(lh_ui_scene_get_hovered(&scene), nullptr);
    EXPECT_FALSE(lh_ui_object_is_hovered(lh_ui_button_get_object_mut(&button)));

    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_MOVE, 12, 12));
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_CANCEL, 12, 12));
    EXPECT_EQ(lh_ui_scene_get_hovered(&scene), nullptr);
    EXPECT_FALSE(lh_ui_object_is_hovered(lh_ui_button_get_object_mut(&button)));
}

TEST(lh_ui_scene, removing_a_subtree_cancels_pointer_and_clears_scene_references)
{
    lh_ui_object_t root;
    lh_ui_button_t button;
    lh_ui_scene_t scene;
    lh_math_rect_t root_bounds, button_bounds;

    lh_math_rect_init(&root_bounds, 0, 0, 64, 48);
    lh_math_rect_init(&button_bounds, 8, 8, 24, 16);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_object_set_class(&root, &interceptor_class);
    lh_ui_button_init(&button, &button_bounds, "OK", 2, nullptr);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_button_get_object_mut(&button)));
    lh_ui_scene_init(&scene, &root);
    intercepted_cancels = 0;
    ASSERT_TRUE(lh_ui_scene_try_set_focus_scope(&scene, lh_ui_button_get_object_mut(&button)));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 6, LH_UI_POINTER_DOWN, 12, 12));

    ASSERT_TRUE(lh_ui_scene_try_remove_child(&scene, &root, lh_ui_button_get_object_mut(&button)));

    EXPECT_EQ(intercepted_cancels, 1);
    EXPECT_EQ(lh_ui_scene_get_pointer_slot(&scene, 6), LH_UI_SCENE_POINTER_CAPACITY);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), nullptr);
    EXPECT_EQ(lh_ui_scene_get_focus_scope(&scene), nullptr);
    EXPECT_EQ(lh_ui_scene_get_hovered(&scene), nullptr);
    EXPECT_EQ(lh_ui_object_get_parent(lh_ui_button_get_object_mut(&button)), nullptr);
}
