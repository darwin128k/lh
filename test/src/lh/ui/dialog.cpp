#include <lh/ui/button.h>
#include <lh/ui/box.h>
#include <lh/ui/dialog.h>
#include <lh/ui/resize/grip.h>
#include <lh/ui/scene.h>

#include <gtest/gtest.h>

/* The dialog holds a window of the caller's (here a plain 60 by 40 object with a
   button and a resize grip in its corner): it centres it, scopes the focus to it,
   takes the pointer from the scene below, keeps a resized window centred and puts
   the focus back on close. */
TEST(lh_ui_dialog, centers_its_window_scopes_focus_and_restores_previous_focus)
{
    lh_math_rect_t scene_bounds;
    lh_math_rect_init(&scene_bounds, 0, 0, 100, 80);
    lh_math_rect_t button_bounds;
    lh_math_rect_init(&button_bounds, 0, 0, 32, 8);
    lh_math_rect_t window_bounds;
    lh_math_rect_init(&window_bounds, 0, 0, 60, 40);
    lh_math_rect_t grip_bounds;
    lh_math_rect_init(&grip_bounds, 52, 32, 8, 8);
    lh_ui_object_t root;
    lh_ui_object_init(&root, &scene_bounds);
    lh_ui_button_t background_button;
    lh_ui_button_init(&background_button, &button_bounds, "BACKGROUND", 10, nullptr);
    lh_ui_dialog_t dialog;
    lh_ui_dialog_init(&dialog, &scene_bounds);
    lh_ui_object_t window;
    lh_ui_object_init(&window, &window_bounds);
    lh_ui_button_t accept_button;
    lh_ui_button_init(&accept_button, &button_bounds, "OK", 2, nullptr);
    lh_ui_button_t later_button;
    lh_ui_button_init(&later_button, &button_bounds, "LATER", 5, nullptr);
    lh_ui_resize_grip_t grip;
    lh_ui_resize_grip_init(&grip, &grip_bounds, &window);
    lh_ui_resize_grip_set_minimum_size(&grip, 32, 24);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_button_get_object_mut(&background_button)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_dialog_get_object_mut(&dialog)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_button_get_object_mut(&later_button)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_dialog_get_object_mut(&dialog), &window));
    ASSERT_TRUE(lh_ui_object_try_add_child(&window, lh_ui_button_get_object_mut(&accept_button)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&window, lh_ui_resize_grip_get_object_mut(&grip)));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, &root);
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_ui_scene_hit_test(&scene, 2, 2), lh_ui_button_get_object_mut(&later_button));
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, lh_ui_button_get_object_mut(&background_button)));

    ASSERT_TRUE(lh_ui_dialog_try_open(&dialog, &scene));
    EXPECT_TRUE(lh_ui_dialog_is_open(&dialog));
    EXPECT_EQ(lh_ui_scene_get_focus_scope(&scene), lh_ui_dialog_get_object_mut(&dialog));
    EXPECT_EQ(lh_ui_scene_hit_test(&scene, 2, 2), lh_ui_dialog_get_object_mut(&dialog));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object_mut(&accept_button));
    EXPECT_FALSE(
        lh_ui_scene_try_set_focus(&scene, lh_ui_button_get_object_mut(&background_button)));
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&window)), 20);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&window)), 20);
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_DOWN, 2, 2));
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_UP, 2, 2));

    /* The grip sits at 72 .. 80, 52 .. 60: a drag of 10 by 10 grows the window, and
       the dialog centres it again at its new size. */
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 3, LH_UI_POINTER_DOWN, 79, 59));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 3, LH_UI_POINTER_MOVE, 89, 69));
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&window)), 70);
    EXPECT_EQ(lh_math_rect_get_height(lh_ui_object_get_bounds(&window)), 50);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&window)), 15);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&window)), 15);
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 3, LH_UI_POINTER_UP, 89, 69));

    ASSERT_TRUE(lh_ui_dialog_try_close(&dialog, &scene));
    EXPECT_FALSE(lh_ui_dialog_is_open(&dialog));
    EXPECT_EQ(lh_ui_scene_get_focus_scope(&scene), nullptr);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object_mut(&background_button));
}

/* The backdrop is the style's background, as every box's. */
TEST(lh_ui_dialog, the_backdrop_is_the_background_of_its_style)
{
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 100, 80);
    lh_ui_dialog_t dialog;
    lh_ui_dialog_init(&dialog, &bounds);
    const lh_ui_object_class_t *klass =
        lh_ui_object_get_class(lh_ui_dialog_get_object_mut(&dialog));

    EXPECT_EQ(lh_ui_object_class_get_paint(klass), &lh_ui_box_paint_object);
    EXPECT_EQ(lh_ui_object_class_get_layout(klass), &lh_ui_box_arrange_center);
    EXPECT_FALSE(lh_ui_object_is_visible(lh_ui_dialog_get_object_mut(&dialog)));
}

TEST(lh_ui_dialog, nested_dialogs_must_close_from_the_top_and_restore_parent_focus)
{
    lh_math_rect_t scene_bounds;
    lh_math_rect_init(&scene_bounds, 0, 0, 100, 80);
    lh_math_rect_t nested_bounds;
    lh_math_rect_init(&nested_bounds, 0, 0, 80, 60);
    lh_math_rect_t button_bounds;
    lh_math_rect_init(&button_bounds, 0, 0, 24, 8);
    lh_math_rect_t parent_window_bounds;
    lh_math_rect_init(&parent_window_bounds, 0, 0, 80, 60);
    lh_math_rect_t nested_window_bounds;
    lh_math_rect_init(&nested_window_bounds, 0, 0, 48, 32);
    lh_ui_object_t root;
    lh_ui_object_init(&root, &scene_bounds);
    lh_ui_dialog_t parent;
    lh_ui_dialog_init(&parent, &scene_bounds);
    lh_ui_object_t parent_window;
    lh_ui_object_init(&parent_window, &parent_window_bounds);
    lh_ui_button_t parent_button;
    lh_ui_button_init(&parent_button, &button_bounds, "NEXT", 4, nullptr);
    lh_ui_dialog_t nested;
    lh_ui_dialog_init(&nested, &nested_bounds);
    lh_ui_object_t nested_window;
    lh_ui_object_init(&nested_window, &nested_window_bounds);
    lh_ui_button_t nested_button;
    lh_ui_button_init(&nested_button, &button_bounds, "DONE", 4, nullptr);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_dialog_get_object_mut(&parent)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_dialog_get_object_mut(&parent), &parent_window));
    ASSERT_TRUE(
        lh_ui_object_try_add_child(&parent_window, lh_ui_button_get_object_mut(&parent_button)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&parent_window, lh_ui_dialog_get_object_mut(&nested)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_dialog_get_object_mut(&nested), &nested_window));
    ASSERT_TRUE(
        lh_ui_object_try_add_child(&nested_window, lh_ui_button_get_object_mut(&nested_button)));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, &root);
    lh_ui_scene_layout(&scene);

    ASSERT_TRUE(lh_ui_dialog_try_open(&parent, &scene));
    ASSERT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object_mut(&parent_button));
    ASSERT_TRUE(lh_ui_dialog_try_open(&nested, &scene));
    EXPECT_EQ(lh_ui_scene_get_focus_scope(&scene), lh_ui_dialog_get_object_mut(&nested));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object_mut(&nested_button));
    EXPECT_FALSE(lh_ui_dialog_try_close(&parent, &scene));

    lh_ui_input_t input;
    lh_ui_input_init(&input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_CANCEL);
    EXPECT_EQ(lh_ui_scene_update(&scene, &input), 0);
    EXPECT_FALSE(lh_ui_dialog_is_open(&nested));
    EXPECT_TRUE(lh_ui_dialog_is_open(&parent));
    EXPECT_EQ(lh_ui_scene_get_focus_scope(&scene), lh_ui_dialog_get_object_mut(&parent));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object_mut(&parent_button));
    EXPECT_EQ(lh_ui_scene_update(&scene, &input), 0);
    EXPECT_FALSE(lh_ui_dialog_is_open(&parent));
    EXPECT_EQ(lh_ui_scene_get_focus_scope(&scene), nullptr);
}

TEST(lh_ui_dialog, closing_falls_back_when_saved_focus_scope_was_hidden)
{
    lh_math_rect_t scene_bounds;
    lh_math_rect_init(&scene_bounds, 0, 0, 100, 80);
    lh_math_rect_t child_bounds;
    lh_math_rect_init(&child_bounds, 0, 0, 32, 8);
    lh_math_rect_t window_bounds;
    lh_math_rect_init(&window_bounds, 0, 0, 60, 40);
    lh_ui_object_t root;
    lh_ui_object_init(&root, &scene_bounds);
    lh_ui_object_t background_scope;
    lh_ui_object_init(&background_scope, &scene_bounds);
    lh_ui_button_t background_button;
    lh_ui_button_init(&background_button, &child_bounds, "BACKGROUND", 10, nullptr);
    lh_ui_dialog_t dialog;
    lh_ui_dialog_init(&dialog, &scene_bounds);
    lh_ui_object_t window;
    lh_ui_object_init(&window, &window_bounds);
    lh_ui_button_t accept_button;
    lh_ui_button_init(&accept_button, &child_bounds, "OK", 2, nullptr);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &background_scope));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_dialog_get_object_mut(&dialog)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&background_scope,
                                           lh_ui_button_get_object_mut(&background_button)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_dialog_get_object_mut(&dialog), &window));
    ASSERT_TRUE(lh_ui_object_try_add_child(&window, lh_ui_button_get_object_mut(&accept_button)));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, &root);
    lh_ui_scene_layout(&scene);
    ASSERT_TRUE(lh_ui_scene_try_set_focus_scope(&scene, &background_scope));
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, lh_ui_button_get_object_mut(&background_button)));
    ASSERT_TRUE(lh_ui_dialog_try_open(&dialog, &scene));

    lh_ui_object_set_visible(&background_scope, lh_bool_false);
    ASSERT_TRUE(lh_ui_dialog_try_close(&dialog, &scene));
    EXPECT_EQ(lh_ui_scene_get_focus_scope(&scene), nullptr);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), nullptr);
}

TEST(lh_ui_dialog, scene_cancel_closes_dialog_and_restores_focus)
{
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 100, 80);
    lh_math_rect_t button_bounds;
    lh_math_rect_init(&button_bounds, 0, 0, 32, 8);
    lh_math_rect_t window_bounds;
    lh_math_rect_init(&window_bounds, 0, 0, 60, 40);
    lh_ui_object_t root;
    lh_ui_object_init(&root, &bounds);
    lh_ui_button_t background_button;
    lh_ui_button_init(&background_button, &button_bounds, "BACKGROUND", 10, nullptr);
    lh_ui_dialog_t dialog;
    lh_ui_dialog_init(&dialog, &bounds);
    lh_ui_object_t window;
    lh_ui_object_init(&window, &window_bounds);
    lh_ui_button_t dialog_button;
    lh_ui_button_init(&dialog_button, &button_bounds, "CONTINUE", 8, nullptr);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_button_get_object_mut(&background_button)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_dialog_get_object_mut(&dialog)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_dialog_get_object_mut(&dialog), &window));
    ASSERT_TRUE(lh_ui_object_try_add_child(&window, lh_ui_button_get_object_mut(&dialog_button)));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, &root);
    lh_ui_scene_layout(&scene);
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, lh_ui_button_get_object_mut(&background_button)));
    ASSERT_TRUE(lh_ui_dialog_try_open(&dialog, &scene));
    ASSERT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object_mut(&dialog_button));

    lh_ui_input_t input;
    lh_ui_input_init(&input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_CANCEL);
    EXPECT_EQ(lh_ui_scene_update(&scene, &input), 0);
    EXPECT_FALSE(lh_ui_dialog_is_open(&dialog));
    EXPECT_EQ(lh_ui_scene_get_focus_scope(&scene), nullptr);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object_mut(&background_button));
}
