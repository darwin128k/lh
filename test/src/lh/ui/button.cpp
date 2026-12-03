#include <lh/ui/button.h>
#include <lh/ui/input.h>
#include <lh/ui/scene.h>

#include <gtest/gtest.h>

namespace
{
void
activate_count(void *context, lh_ui_button_t *)
{
    ++*static_cast<int *>(context);
}
} // namespace

TEST(lh_ui_button, scene_moves_focus_and_activates_on_accept_action)
{
    lh_math_rect_t root_bounds, first_bounds, second_bounds;
    lh_ui_object_t root;
    lh_ui_button_t first, second;
    lh_ui_scene_t scene;
    lh_ui_input_t input{};
    int first_activations = 0;
    int second_activations = 0;

    lh_math_rect_init(&root_bounds, 0, 0, 100, 40);
    lh_math_rect_init(&first_bounds, 0, 0, 30, 12);
    lh_math_rect_init(&second_bounds, 0, 0, 30, 12);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_button_init(&first, &first_bounds, "ONE", 3, nullptr);
    lh_ui_button_init(&second, &second_bounds, "TWO", 3, nullptr);
    lh_ui_button_set_activate(&first, activate_count, &first_activations);
    lh_ui_button_set_activate(&second, activate_count, &second_activations);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_button_get_object_mut(&first)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_button_get_object_mut(&second)));
    lh_ui_scene_init(&scene, &root);

    lh_ui_input_set_pressed(&input, LH_UI_INPUT_RIGHT);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object_mut(&first));
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_ACCEPT);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(first_activations, 1);
    EXPECT_EQ(second_activations, 0);

    lh_ui_input_set_pressed(&input, 0);
    lh_ui_scene_update(&scene, &input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_DOWN);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object_mut(&second));
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_ACCEPT);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(second_activations, 1);

    lh_ui_object_set_enabled(lh_ui_button_get_object_mut(&second), lh_bool_false);
    lh_ui_input_set_pressed(&input, 0);
    lh_ui_scene_update(&scene, &input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_ACCEPT);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(second_activations, 1);
}

TEST(lh_ui_button, shared_style_shadow_changes_damage_old_and_new_overflow)
{
    lh_math_rect_t root_bounds, button_bounds, viewport, storage[4];
    lh_ui_object_t root;
    lh_ui_button_t button;
    lh_ui_style_t style;
    lh_ui_scene_t scene;
    lh_ui_damage_t damage;

    lh_math_rect_init(&root_bounds, 0, 0, 64, 48);
    lh_math_rect_init(&button_bounds, 10, 10, 8, 8);
    lh_math_rect_init(&viewport, 0, 0, 64, 48);
    lh_ui_style_init(&style);
    lh_ui_style_set_shadow(&style, 2, 1, 0x000000FFu);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_button_init(&button, &button_bounds, "OK", 2, &style);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_button_get_object_mut(&button)));
    lh_ui_scene_init(&scene, &root);
    lh_ui_damage_init(&damage, storage, 4, &viewport);
    lh_ui_scene_set_damage(&scene, &damage);
    lh_ui_damage_clear(&damage);

    lh_ui_style_set_shadow(&style, -3, -2, 0x000000FFu);
    lh_ui_scene_sync_styles(&scene);

    ASSERT_EQ(lh_ui_damage_get_size(&damage), 1);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_damage_get_rectangle(&damage, 0)), 7);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_damage_get_rectangle(&damage, 0)), 8);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_damage_get_rectangle(&damage, 0)), 13);
    EXPECT_EQ(lh_math_rect_get_height(lh_ui_damage_get_rectangle(&damage, 0)), 11);
}

TEST(lh_ui_button, level_one_accessors_round_trip_borrowed_fields)
{
    lh_ui_button_t button;
    lh_math_rect_t bounds;
    const char label[] = "ACCESSOR";
    int context = 0;

    lh_math_rect_init(&bounds, 0, 0, 40, 16);
    lh_ui_button_init(&button, &bounds, nullptr, 0, nullptr);
    lh_ui_button_set_label_text(&button, label);
    lh_ui_button_set_length(&button, 8);
    lh_ui_button_set_activate_callback(&button, activate_count);
    lh_ui_button_set_context(&button, &context);

    EXPECT_EQ(lh_ui_button_get_text(&button), label);
    EXPECT_EQ(lh_ui_button_get_length(&button), 8);
    EXPECT_EQ(lh_ui_button_get_activate_callback(&button), activate_count);
    EXPECT_EQ(lh_ui_button_get_context(&button), &context);
    EXPECT_EQ(lh_ui_button_get_context_mut(&button), &context);
}
