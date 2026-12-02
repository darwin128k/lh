extern "C"
{
#include <lh/ui/button.h>
#include <lh/ui/dialog.h>
#include <lh/ui/scene.h>
}

#include <gtest/gtest.h>

TEST(lh_ui_dialog, centers_modal_window_scopes_focus_and_restores_previous_focus)
{
    lh_ui_rect_t scene_bounds, button_bounds;
    lh_ui_object_t root;
    lh_ui_dialog_t dialog;
    lh_ui_button_t background_button, accept_button, later_button;
    lh_ui_scene_t scene;

    lh_ui_rect_set(&scene_bounds, 0, 0, 100, 80);
    lh_ui_rect_set(&button_bounds, 0, 0, 32, 8);
    lh_ui_object_init(&root, &scene_bounds);
    lh_ui_button_init(&background_button, &button_bounds, "BACKGROUND", 10, nullptr);
    lh_ui_dialog_init(&dialog, &scene_bounds, 60, 40, "CONFIRM", 7, nullptr,
                      1, 8, 0, 0x101020FFu);
    lh_ui_button_init(&accept_button, &button_bounds, "OK", 2, nullptr);
    lh_ui_button_init(&later_button, &button_bounds, "LATER", 5, nullptr);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root,
                                           lh_ui_button_get_object(&background_button)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_dialog_get_object(&dialog)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root,
                                           lh_ui_button_get_object(&later_button)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_window_get_object(
                                               lh_ui_dialog_get_window(&dialog)),
                                           lh_ui_button_get_object(&accept_button)));
    lh_ui_scene_init(&scene, &root);
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_ui_scene_hit_test(&scene, 2, 2),
              lh_ui_button_get_object(&later_button));
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene,
                                          lh_ui_button_get_object(&background_button)));

    ASSERT_TRUE(lh_ui_dialog_try_open(&dialog, &scene));
    EXPECT_TRUE(lh_ui_dialog_is_open(&dialog));
    EXPECT_EQ(lh_ui_scene_get_focus_scope(&scene), lh_ui_dialog_get_object(&dialog));
    EXPECT_EQ(lh_ui_scene_hit_test(&scene, 2, 2), lh_ui_dialog_get_object(&dialog));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object(&accept_button));
    EXPECT_FALSE(lh_ui_scene_try_set_focus(&scene,
                                           lh_ui_button_get_object(&background_button)));
    EXPECT_EQ(lh_ui_rect_get_x(lh_ui_object_get_bounds(
                  lh_ui_window_get_object(lh_ui_dialog_get_window(&dialog)))), 20);
    EXPECT_EQ(lh_ui_rect_get_y(lh_ui_object_get_bounds(
                  lh_ui_window_get_object(lh_ui_dialog_get_window(&dialog)))), 20);
    EXPECT_EQ(lh_ui_scene_hit_test(&scene, 2, 2), lh_ui_dialog_get_object(&dialog));
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_DOWN, 2, 2));
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_UP, 2, 2));

    lh_ui_window_t *window = lh_ui_dialog_get_window(&dialog);
    lh_ui_window_set_resize_minimum_size(window, 32, 24);
    lh_ui_window_set_resizable(window, lh_bool_true);
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 3, LH_UI_POINTER_DOWN, 79, 59));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 3, LH_UI_POINTER_MOVE, 89, 69));
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_ui_rect_get_width(lh_ui_object_get_bounds(
                  lh_ui_window_get_object(window))), 70);
    EXPECT_EQ(lh_ui_rect_get_height(lh_ui_object_get_bounds(
                  lh_ui_window_get_object(window))), 50);
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 3, LH_UI_POINTER_UP, 89, 69));

    ASSERT_TRUE(lh_ui_dialog_try_close(&dialog, &scene));
    EXPECT_FALSE(lh_ui_dialog_is_open(&dialog));
    EXPECT_EQ(lh_ui_scene_get_focus_scope(&scene), nullptr);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene),
              lh_ui_button_get_object(&background_button));
}

TEST(lh_ui_dialog, nested_dialogs_must_close_from_the_top_and_restore_parent_focus)
{
    lh_ui_rect_t scene_bounds, nested_bounds, button_bounds;
    lh_ui_object_t root;
    lh_ui_dialog_t parent, nested;
    lh_ui_button_t parent_button, nested_button;
    lh_ui_scene_t scene;
    lh_ui_input_t input;

    lh_ui_rect_set(&scene_bounds, 0, 0, 100, 80);
    lh_ui_rect_set(&nested_bounds, 0, 0, 80, 60);
    lh_ui_rect_set(&button_bounds, 0, 0, 24, 8);
    lh_ui_object_init(&root, &scene_bounds);
    lh_ui_dialog_init(&parent, &scene_bounds, 80, 60, "PARENT", 6, nullptr,
                      1, 8, 0, 0x101020FFu);
    lh_ui_button_init(&parent_button, &button_bounds, "NEXT", 4, nullptr);
    lh_ui_dialog_init(&nested, &nested_bounds, 48, 32, "DETAILS", 7, nullptr,
                      1, 8, 0, 0x101020FFu);
    lh_ui_button_init(&nested_button, &button_bounds, "DONE", 4, nullptr);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_dialog_get_object(&parent)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_window_get_object(
                                               lh_ui_dialog_get_window(&parent)),
                                           lh_ui_button_get_object(&parent_button)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_window_get_object(
                                               lh_ui_dialog_get_window(&parent)),
                                           lh_ui_dialog_get_object(&nested)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_window_get_object(
                                               lh_ui_dialog_get_window(&nested)),
                                           lh_ui_button_get_object(&nested_button)));
    lh_ui_scene_init(&scene, &root);
    lh_ui_scene_layout(&scene);

    ASSERT_TRUE(lh_ui_dialog_try_open(&parent, &scene));
    ASSERT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object(&parent_button));
    ASSERT_TRUE(lh_ui_dialog_try_open(&nested, &scene));
    EXPECT_EQ(lh_ui_scene_get_focus_scope(&scene), lh_ui_dialog_get_object(&nested));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object(&nested_button));
    EXPECT_FALSE(lh_ui_dialog_try_close(&parent, &scene));

    lh_ui_input_init(&input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_CANCEL);
    EXPECT_EQ(lh_ui_scene_update(&scene, &input), 0);
    EXPECT_FALSE(lh_ui_dialog_is_open(&nested));
    EXPECT_TRUE(lh_ui_dialog_is_open(&parent));
    EXPECT_EQ(lh_ui_scene_get_focus_scope(&scene), lh_ui_dialog_get_object(&parent));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object(&parent_button));
    EXPECT_EQ(lh_ui_scene_update(&scene, &input), 0);
    EXPECT_FALSE(lh_ui_dialog_is_open(&parent));
    EXPECT_EQ(lh_ui_scene_get_focus_scope(&scene), nullptr);
}

TEST(lh_ui_dialog, closing_falls_back_when_saved_focus_scope_was_hidden)
{
    lh_ui_rect_t scene_bounds, child_bounds;
    lh_ui_object_t root, background_scope;
    lh_ui_dialog_t dialog;
    lh_ui_button_t background_button, accept_button;
    lh_ui_scene_t scene;

    lh_ui_rect_set(&scene_bounds, 0, 0, 100, 80);
    lh_ui_rect_set(&child_bounds, 0, 0, 32, 8);
    lh_ui_object_init(&root, &scene_bounds);
    lh_ui_object_init(&background_scope, &scene_bounds);
    lh_ui_button_init(&background_button, &child_bounds, "BACKGROUND", 10, nullptr);
    lh_ui_dialog_init(&dialog, &scene_bounds, 60, 40, "CONFIRM", 7, nullptr,
                      1, 8, 0, 0x101020FFu);
    lh_ui_button_init(&accept_button, &child_bounds, "OK", 2, nullptr);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &background_scope));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_dialog_get_object(&dialog)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&background_scope,
                                           lh_ui_button_get_object(&background_button)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_window_get_object(
                                               lh_ui_dialog_get_window(&dialog)),
                                           lh_ui_button_get_object(&accept_button)));
    lh_ui_scene_init(&scene, &root);
    lh_ui_scene_layout(&scene);
    ASSERT_TRUE(lh_ui_scene_try_set_focus_scope(&scene, &background_scope));
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene,
                                          lh_ui_button_get_object(&background_button)));
    ASSERT_TRUE(lh_ui_dialog_try_open(&dialog, &scene));

    lh_ui_object_set_visible(&background_scope, lh_bool_false);
    ASSERT_TRUE(lh_ui_dialog_try_close(&dialog, &scene));
    EXPECT_EQ(lh_ui_scene_get_focus_scope(&scene), nullptr);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), nullptr);
}

TEST(lh_ui_dialog, scene_cancel_closes_dialog_and_restores_focus)
{
    lh_ui_rect_t bounds, button_bounds;
    lh_ui_object_t root;
    lh_ui_button_t background_button, dialog_button;
    lh_ui_dialog_t dialog;
    lh_ui_scene_t scene;
    lh_ui_input_t input;

    lh_ui_rect_set(&bounds, 0, 0, 100, 80);
    lh_ui_rect_set(&button_bounds, 0, 0, 32, 8);
    lh_ui_object_init(&root, &bounds);
    lh_ui_button_init(&background_button, &button_bounds, "BACKGROUND", 10, nullptr);
    lh_ui_dialog_init(&dialog, &bounds, 60, 40, "CONFIRM", 7, nullptr,
                      1, 8, 0, 0x101020FFu);
    lh_ui_button_init(&dialog_button, &button_bounds, "CONTINUE", 8, nullptr);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root,
                                           lh_ui_button_get_object(&background_button)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_dialog_get_object(&dialog)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_window_get_object(
                                               lh_ui_dialog_get_window(&dialog)),
                                           lh_ui_button_get_object(&dialog_button)));
    lh_ui_scene_init(&scene, &root);
    lh_ui_scene_layout(&scene);
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene,
                                          lh_ui_button_get_object(&background_button)));
    ASSERT_TRUE(lh_ui_dialog_try_open(&dialog, &scene));
    ASSERT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object(&dialog_button));

    lh_ui_input_init(&input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_CANCEL);
    EXPECT_EQ(lh_ui_scene_update(&scene, &input), 0);
    EXPECT_FALSE(lh_ui_dialog_is_open(&dialog));
    EXPECT_EQ(lh_ui_scene_get_focus_scope(&scene), nullptr);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene),
              lh_ui_button_get_object(&background_button));
}
