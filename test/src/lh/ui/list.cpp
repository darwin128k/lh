#include <lh/ui/button.h>
#include <lh/ui/input.h>
#include <lh/ui/list.h>

#include <gtest/gtest.h>
#include <cstdio>

static void
list_pointer_activate(void *context, lh_ui_button_t *)
{
    ++*static_cast<int *>(context);
}

namespace
{
struct virtual_list_source
{
    char labels[100][12]{};
    int bind_calls{};
    lh_u8_t generation{};
};

void
virtual_list_bind(lh_ui_object_t *row, lh_u16_t index, void *context)
{
    auto *source = static_cast<virtual_list_source *>(context);
    int length =
        std::snprintf(source->labels[index], sizeof(source->labels[index]), "G%uI%03u",
                      static_cast<unsigned>(source->generation), static_cast<unsigned>(index));
    lh_ui_button_change_text(reinterpret_cast<lh_ui_button_t *>(row), source->labels[index],
                             static_cast<lh_u16_t>(length));
    ++source->bind_calls;
}

void
virtual_list_noop_bind(lh_ui_object_t *, lh_u16_t, void *)
{
}
} // namespace

TEST(lh_ui_list, lays_out_rows_and_uses_scene_focus_as_wrapping_selection)
{
    lh_ui_input_t input{};

    lh_math_rect_t root_bounds;
    lh_math_rect_init(&root_bounds, 0, 0, 120, 40);
    lh_math_rect_t list_bounds;
    lh_math_rect_init(&list_bounds, 4, 3, 100, 30);
    lh_math_rect_t row_bounds;
    lh_math_rect_init(&row_bounds, 0, 0, 30, 5);
    lh_ui_object_t root;
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_list_t list;
    lh_ui_list_init(&list, &list_bounds, 2);
    lh_ui_style_t padding_style;
    lh_ui_style_init(&padding_style);
    lh_ui_style_set_padding(&padding_style, 2, 4, 3, 5);
    lh_ui_object_change_style(lh_ui_list_get_object_mut(&list), &padding_style);
    lh_ui_button_t first;
    lh_ui_button_init(&first, &row_bounds, "FIRST", 5, nullptr);
    lh_ui_button_t second;
    lh_ui_button_init(&second, &row_bounds, "SECOND", 6, nullptr);
    lh_ui_object_t outsider;
    lh_ui_object_init(&outsider, &row_bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_list_get_object_mut(&list),
                                           lh_ui_button_get_object_mut(&first)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_list_get_object_mut(&list),
                                           lh_ui_button_get_object_mut(&second)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_list_get_object_mut(&list)));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, &root);

    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(lh_ui_button_get_object_mut(&first))), 5);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(lh_ui_button_get_object_mut(&first))), 2);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(lh_ui_button_get_object_mut(&second))), 9);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(lh_ui_button_get_object_mut(&second))),
              91);
    EXPECT_FALSE(lh_ui_list_try_set_selected(&list, &scene, &outsider));

    lh_ui_input_set_pressed(&input, LH_UI_INPUT_RIGHT);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_list_get_selected(&list, &scene), lh_ui_button_get_object_mut(&first));
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_DOWN);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_list_get_selected(&list, &scene), lh_ui_button_get_object_mut(&second));
    lh_ui_input_set_pressed(&input, 0);
    lh_ui_scene_update(&scene, &input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_DOWN);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_list_get_selected(&list, &scene), lh_ui_button_get_object_mut(&first));
}

TEST(lh_ui_list, skips_disabled_rows_during_selection)
{
    lh_ui_input_t input{};
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 80, 30);
    lh_ui_object_t root;
    lh_ui_object_init(&root, &bounds);
    lh_ui_list_t list;
    lh_ui_list_init(&list, &bounds, 0);
    lh_ui_button_t enabled;
    lh_ui_button_init(&enabled, &bounds, "OK", 2, nullptr);
    lh_ui_button_t disabled;
    lh_ui_button_init(&disabled, &bounds, "NO", 2, nullptr);
    lh_ui_object_set_enabled(lh_ui_button_get_object_mut(&disabled), lh_bool_false);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_list_get_object_mut(&list),
                                           lh_ui_button_get_object_mut(&enabled)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_list_get_object_mut(&list),
                                           lh_ui_button_get_object_mut(&disabled)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_list_get_object_mut(&list)));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, &root);

    lh_ui_input_set_pressed(&input, LH_UI_INPUT_DOWN);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_list_get_selected(&list, &scene), lh_ui_button_get_object_mut(&enabled));
    lh_ui_input_set_pressed(&input, 0);
    lh_ui_scene_update(&scene, &input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_DOWN);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_list_get_selected(&list, &scene), lh_ui_button_get_object_mut(&enabled));
}

TEST(lh_ui_list, scrolls_selected_rows_into_view)
{
    lh_ui_input_t input{};
    lh_math_rect_t list_bounds;
    lh_math_rect_init(&list_bounds, 0, 0, 60, 12);
    lh_math_rect_t row_bounds;
    lh_math_rect_init(&row_bounds, 0, 0, 30, 6);
    lh_ui_list_t list;
    lh_ui_list_init(&list, &list_bounds, 0);
    lh_ui_button_t rows[5];
    for (lh_u8_t i = 0; i < 5; ++i)
    {
        lh_ui_button_init(&rows[i], &row_bounds, nullptr, 0, nullptr);
        ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_list_get_object_mut(&list),
                                               lh_ui_button_get_object_mut(&rows[i])));
    }
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_list_get_object_mut(&list));
    lh_ui_scene_layout(&scene);
    ASSERT_TRUE(lh_ui_list_try_set_selected(&list, &scene, lh_ui_button_get_object_mut(&rows[0])));

    for (lh_u8_t i = 0; i < 4; ++i)
    {
        lh_ui_input_set_pressed(&input, LH_UI_INPUT_DOWN);
        lh_ui_scene_update(&scene, &input);
        lh_ui_input_set_pressed(&input, 0);
    }

    EXPECT_EQ(lh_ui_list_get_selected(&list, &scene), lh_ui_button_get_object_mut(&rows[4]));
    EXPECT_EQ(lh_ui_list_get_scroll_offset(&list), 18);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(lh_ui_button_get_object_mut(&rows[4]))), 24);
    lh_math_rect_t absolute;
    ASSERT_TRUE(lh_ui_scene_try_get_absolute_bounds(&scene, lh_ui_button_get_object_mut(&rows[4]),
                                                    &absolute));
    EXPECT_EQ(lh_math_rect_get_y(&absolute), 6);

    ASSERT_TRUE(lh_ui_list_try_set_selected(&list, &scene, lh_ui_button_get_object_mut(&rows[0])));
    EXPECT_EQ(lh_ui_list_get_scroll_offset(&list), 0);
}

TEST(lh_ui_list, spatial_navigation_scrolls_a_focused_row_into_view)
{
    lh_ui_input_t input{};
    lh_math_rect_t list_bounds;
    lh_math_rect_init(&list_bounds, 0, 0, 60, 12);
    lh_math_rect_t row_bounds;
    lh_math_rect_init(&row_bounds, 0, 0, 30, 6);
    lh_ui_list_t list;
    lh_ui_list_init(&list, &list_bounds, 0);
    lh_ui_button_t rows[5];
    for (lh_u8_t i = 0; i < 5; ++i)
    {
        lh_ui_button_init(&rows[i], &row_bounds, nullptr, 0, nullptr);
        ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_list_get_object_mut(&list),
                                               lh_ui_button_get_object_mut(&rows[i])));
    }
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_list_get_object_mut(&list));
    lh_ui_scene_set_navigation_mode_v(&scene, LH_UI_SCENE_NAVIGATION_SPATIAL);
    lh_ui_scene_layout(&scene);
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, lh_ui_button_get_object_mut(&rows[0])));

    for (lh_u8_t i = 1; i < 5; ++i)
    {
        lh_ui_input_set_pressed(&input, LH_UI_INPUT_DOWN);
        lh_ui_scene_update(&scene, &input);
        EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_button_get_object_mut(&rows[i]));
        lh_ui_input_set_pressed(&input, 0);
    }

    EXPECT_EQ(lh_ui_list_get_scroll_offset(&list), 18);
}

TEST(lh_ui_list, pointer_tap_activates_row_and_drag_or_wheel_scrolls)
{
    int activations = 0;
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 60, 12);
    lh_math_rect_t row_bounds;
    lh_math_rect_init(&row_bounds, 0, 0, 30, 6);
    lh_ui_list_t list;
    lh_ui_list_init(&list, &bounds, 0);
    lh_ui_button_t rows[5];
    for (lh_u8_t i = 0; i < 5; ++i)
    {
        lh_ui_button_init(&rows[i], &row_bounds, nullptr, 0, nullptr);
        lh_ui_button_set_activate(&rows[i], list_pointer_activate, &activations);
        ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_list_get_object_mut(&list),
                                               lh_ui_button_get_object_mut(&rows[i])));
    }
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_list_get_object_mut(&list));
    lh_ui_scene_layout(&scene);

    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_DOWN, 2, 2));
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_UP, 2, 2));
    EXPECT_EQ(activations, 1);
    EXPECT_EQ(lh_ui_list_get_selected(&list, &scene), lh_ui_button_get_object_mut(&rows[0]));

    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_DOWN, 2, 2));
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_MOVE, 2, -6));
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_UP, 2, -6));
    EXPECT_EQ(lh_ui_list_get_scroll_offset(&list), 8);
    EXPECT_EQ(activations, 1);

    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_WHEEL_DOWN, 50, 10));
    EXPECT_EQ(lh_ui_list_get_scroll_offset(&list), 18);
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_WHEEL_UP, 50, 10));
    EXPECT_EQ(lh_ui_list_get_scroll_offset(&list), 2);
}

TEST(lh_ui_list, virtual_source_reuses_a_bounded_row_pool_and_keeps_indexed_focus)
{
    lh_ui_object_t *row_objects[6];
    lh_ui_input_t input{};
    virtual_list_source source{};
    const lh_ui_object_class_t *object_class;

    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 60, 16);
    lh_math_rect_t row_bounds;
    lh_math_rect_init(&row_bounds, 0, 0, 30, 8);
    lh_ui_list_t list;
    lh_ui_list_init(&list, &bounds, 0);
    object_class = lh_ui_object_get_class(lh_ui_list_get_object_mut(&list));
    lh_ui_button_t rows[6];
    for (lh_u8_t i = 0; i < 6; ++i)
    {
        lh_ui_button_init(&rows[i], &row_bounds, nullptr, 0, nullptr);
        row_objects[i] = lh_ui_button_get_object_mut(&rows[i]);
        ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_list_get_object_mut(&list), row_objects[i]));
    }
    lh_ui_list_virtual_t virtual_state;
    lh_u16_t indices[6];
    ASSERT_TRUE(lh_ui_list_try_set_virtual_source(&list, &virtual_state, row_objects, indices, 6,
                                                  100, 8, virtual_list_bind, &source));
    EXPECT_NE(lh_ui_object_get_class(lh_ui_list_get_object_mut(&list)), object_class);
    EXPECT_EQ(lh_ui_list_get_item_count(&list), 100);
    EXPECT_EQ(source.bind_calls, 6);
    EXPECT_EQ(lh_ui_list_get_item_index(&list, row_objects[0]), 0);
    EXPECT_EQ(lh_ui_list_get_item_index(&list, row_objects[1]), 1);
    EXPECT_EQ(lh_ui_list_get_item_index(&list, row_objects[2]), 2);

    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_list_get_object_mut(&list));
    lh_ui_scene_layout(&scene);
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, row_objects[0]));
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_DOWN);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_list_get_item_index(&list, lh_ui_scene_get_focused(&scene)), 1);
    lh_ui_input_set_pressed(&input, 0);
    lh_ui_scene_update(&scene, &input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_DOWN);
    lh_ui_scene_update(&scene, &input);

    EXPECT_EQ(lh_ui_list_get_scroll_offset(&list), 8);
    EXPECT_EQ(lh_ui_list_get_item_index(&list, lh_ui_scene_get_focused(&scene)), 2);
    EXPECT_EQ(source.bind_calls, 11);
    bool has_item_one = false;
    bool has_item_two = false;
    bool has_item_six = false;
    for (lh_u8_t i = 0; i < 6; ++i)
    {
        lh_u16_t item_index = lh_ui_list_get_item_index(&list, row_objects[i]);
        if (item_index == 1)
        {
            has_item_one = true;
        }
        if (item_index == 2)
        {
            has_item_two = true;
        }
        if (item_index == 6)
        {
            has_item_six = true;
        }
    }
    EXPECT_TRUE(has_item_one);
    EXPECT_TRUE(has_item_two);
    EXPECT_TRUE(has_item_six);

    source.generation = 1;
    lh_ui_list_refresh_items(&list);
    EXPECT_EQ(source.bind_calls, 17);
    EXPECT_STREQ(lh_ui_button_get_text(reinterpret_cast<const lh_ui_button_t *>(
                     lh_ui_list_get_selected(&list, &scene))),
                 "G1I002");

    lh_ui_object_t *pointer_row = nullptr;
    for (lh_u8_t i = 0; i < 6; ++i)
    {
        if (lh_ui_list_get_item_index(&list, row_objects[i]) == 1)
        {
            pointer_row = row_objects[i];
        }
    }
    ASSERT_NE(pointer_row, nullptr);
    lh_math_rect_t pointer_bounds;
    ASSERT_TRUE(lh_ui_scene_try_get_absolute_bounds(&scene, pointer_row, &pointer_bounds));
    lh_s16_t pointer_x = static_cast<lh_s16_t>(lh_math_rect_get_x(&pointer_bounds) +
                                               lh_math_rect_get_width(&pointer_bounds) / 2);
    lh_s16_t pointer_y = static_cast<lh_s16_t>(lh_math_rect_get_y(&pointer_bounds) +
                                               lh_math_rect_get_height(&pointer_bounds) / 2);
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 7, LH_UI_POINTER_DOWN, pointer_x, pointer_y));
    lh_ui_list_scroll_by(&list, 24);
    EXPECT_EQ(lh_ui_list_get_item_index(&list, lh_ui_scene_get_focused(&scene)), 1);
    EXPECT_EQ(lh_ui_list_get_item_index(&list, pointer_row), 1);
    ASSERT_EQ(lh_ui_list_get_selected(&list, &scene), lh_ui_scene_get_focused(&scene));
    ASSERT_TRUE(
        lh_ui_scene_try_pointer_event(&scene, 7, LH_UI_POINTER_CANCEL, pointer_x, pointer_y));
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_DOWN);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_list_get_item_index(&list, lh_ui_scene_get_focused(&scene)), 2);

    lh_ui_list_set_item_count(&list, 2);
    EXPECT_EQ(lh_ui_list_get_scroll_offset(&list), 0);
    EXPECT_EQ(lh_ui_list_get_item_index(&list, lh_ui_scene_get_focused(&scene)), 1);
    bool has_unbound_row = false;
    for (lh_u8_t i = 0; i < 6; ++i)
    {
        if (lh_ui_list_get_item_index(&list, row_objects[i]) == LH_UI_LIST_NO_ITEM)
        {
            has_unbound_row = true;
        }
    }
    EXPECT_TRUE(has_unbound_row);

    lh_ui_list_clear_virtual_source(&list);
    EXPECT_EQ(lh_ui_object_get_class(lh_ui_list_get_object_mut(&list)), object_class);
    EXPECT_EQ(lh_ui_list_get_item_count(&list), 0);
    EXPECT_EQ(virtual_state.rows, nullptr);
    EXPECT_EQ(virtual_state.indices, nullptr);
    EXPECT_EQ(lh_ui_list_get_selected(&list, &scene), lh_ui_scene_get_focused(&scene));
    for (lh_u8_t i = 0; i < 6; ++i)
    {
        EXPECT_TRUE(lh_ui_object_is_visible(row_objects[i]));
    }
}

TEST(lh_ui_list, virtual_source_keeps_partially_visible_row_with_top_padding)
{
    lh_ui_object_t *row_objects[6];
    virtual_list_source source{};

    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 60, 16);
    lh_math_rect_t row_bounds;
    lh_math_rect_init(&row_bounds, 0, 0, 30, 8);
    lh_ui_list_t list;
    lh_ui_list_init(&list, &bounds, 0);
    lh_ui_style_t padding_style;
    lh_ui_style_init(&padding_style);
    lh_ui_style_set_padding(&padding_style, 8, 0, 0, 0);
    lh_ui_object_change_style(lh_ui_list_get_object_mut(&list), &padding_style);
    lh_ui_button_t rows[6];
    for (lh_u8_t i = 0; i < 6; ++i)
    {
        lh_ui_button_init(&rows[i], &row_bounds, nullptr, 0, nullptr);
        row_objects[i] = lh_ui_button_get_object_mut(&rows[i]);
        ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_list_get_object_mut(&list), row_objects[i]));
    }
    lh_ui_list_virtual_t virtual_state;
    lh_u16_t indices[6];
    ASSERT_TRUE(lh_ui_list_try_set_virtual_source(&list, &virtual_state, row_objects, indices, 6,
                                                  100, 8, virtual_list_bind, &source));

    lh_ui_list_scroll_by(&list, 8);

    EXPECT_EQ(lh_ui_list_get_scroll_offset(&list), 8);
    EXPECT_EQ(lh_ui_list_get_item_index(&list, row_objects[0]), 0);
    EXPECT_EQ(lh_ui_list_get_item_index(&list, row_objects[1]), 1);
    EXPECT_TRUE(lh_ui_object_is_visible(row_objects[0]));
}

TEST(lh_ui_list, virtual_source_rejects_invalid_pools_without_partial_registration)
{
    lh_ui_list_virtual_t virtual_state{};
    lh_ui_object_t *row_objects[6];
    lh_ui_object_t *duplicate_rows[6];
    virtual_list_source source{};

    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 60, 16);
    lh_math_rect_t row_bounds;
    lh_math_rect_init(&row_bounds, 0, 0, 60, 8);
    lh_ui_list_t list;
    lh_ui_list_init(&list, &bounds, 0);
    lh_ui_button_t rows[6];
    lh_u16_t indices[6];
    for (lh_u8_t i = 0; i < 6; ++i)
    {
        lh_ui_button_init(&rows[i], &row_bounds, nullptr, 0, nullptr);
        row_objects[i] = lh_ui_button_get_object_mut(&rows[i]);
        duplicate_rows[i] = row_objects[i];
        indices[i] = 77;
        ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_list_get_object_mut(&list), row_objects[i]));
    }
    duplicate_rows[1] = duplicate_rows[0];

    EXPECT_FALSE(lh_ui_list_try_set_virtual_source(&list, nullptr, row_objects, indices, 6, 100, 8,
                                                   virtual_list_bind, &source));
    EXPECT_FALSE(lh_ui_list_try_set_virtual_source(&list, &virtual_state, row_objects, indices, 5,
                                                   100, 8, virtual_list_bind, &source));
    EXPECT_FALSE(lh_ui_list_try_set_virtual_source(&list, &virtual_state, duplicate_rows, indices,
                                                   6, 100, 8, virtual_list_bind, &source));
    EXPECT_EQ(lh_ui_list_get_item_count(&list), 0);
    for (lh_u8_t i = 0; i < 6; ++i)
    {
        EXPECT_EQ(indices[i], 77);
        EXPECT_TRUE(lh_ui_object_is_visible(row_objects[i]));
    }
}

TEST(lh_ui_list, virtual_source_focuses_an_offscreen_item_by_model_index)
{
    lh_ui_object_t *row_objects[6];
    virtual_list_source source{};

    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 60, 16);
    lh_math_rect_t row_bounds;
    lh_math_rect_init(&row_bounds, 0, 0, 30, 8);
    lh_ui_list_t list;
    lh_ui_list_init(&list, &bounds, 0);
    lh_ui_button_t rows[6];
    for (lh_u8_t i = 0; i < 6; ++i)
    {
        lh_ui_button_init(&rows[i], &row_bounds, nullptr, 0, nullptr);
        row_objects[i] = lh_ui_button_get_object_mut(&rows[i]);
        ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_list_get_object_mut(&list), row_objects[i]));
    }
    lh_ui_list_virtual_t virtual_state;
    lh_u16_t indices[6];
    ASSERT_TRUE(lh_ui_list_try_set_virtual_source(&list, &virtual_state, row_objects, indices, 6,
                                                  100, 8, virtual_list_bind, &source));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_list_get_object_mut(&list));
    lh_ui_scene_layout(&scene);

    ASSERT_TRUE(lh_ui_list_try_set_selected_index(&list, &scene, 75));
    EXPECT_EQ(lh_ui_list_get_item_index(&list, lh_ui_scene_get_focused(&scene)), 75);
    EXPECT_GT(lh_ui_list_get_scroll_offset(&list), 0);
    EXPECT_FALSE(lh_ui_list_try_set_selected_index(&list, &scene, 100));
    EXPECT_EQ(lh_ui_list_get_item_index(&list, lh_ui_scene_get_focused(&scene)), 75);
}

TEST(lh_ui_list, virtual_navigation_wraps_at_the_reachable_coordinate_limit)
{
    lh_ui_object_t *row_objects[6];
    lh_ui_input_t input{};

    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 60, 1);
    lh_math_rect_t row_bounds;
    lh_math_rect_init(&row_bounds, 0, 0, 60, 1);
    lh_ui_list_t list;
    lh_ui_list_init(&list, &bounds, 0);
    lh_ui_button_t rows[6];
    for (lh_u8_t i = 0; i < 6; ++i)
    {
        lh_ui_button_init(&rows[i], &row_bounds, nullptr, 0, nullptr);
        row_objects[i] = lh_ui_button_get_object_mut(&rows[i]);
        ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_list_get_object_mut(&list), row_objects[i]));
    }
    lh_ui_list_virtual_t virtual_state;
    lh_u16_t indices[6];
    ASSERT_TRUE(lh_ui_list_try_set_virtual_source(&list, &virtual_state, row_objects, indices, 6,
                                                  65535, 1, virtual_list_noop_bind, nullptr));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_list_get_object_mut(&list));
    lh_ui_scene_layout(&scene);

    indices[0] = 32767;
    ASSERT_TRUE(lh_ui_list_try_set_selected(&list, &scene, row_objects[0]));
    EXPECT_EQ(lh_ui_list_get_scroll_offset(&list), 32767);
    EXPECT_EQ(lh_ui_list_get_item_index(&list, lh_ui_scene_get_focused(&scene)), 32767);
    EXPECT_FALSE(lh_ui_list_try_set_selected_index(&list, &scene, 32768));
    EXPECT_EQ(lh_ui_list_get_item_index(&list, lh_ui_scene_get_focused(&scene)), 32767);

    lh_ui_input_set_pressed(&input, LH_UI_INPUT_DOWN);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_list_get_scroll_offset(&list), 0);
    EXPECT_EQ(lh_ui_list_get_item_index(&list, lh_ui_scene_get_focused(&scene)), 0);
}

TEST(lh_ui_list, storage_accessors_round_trip_embedded_and_pointer_state)
{
    lh_math_rect_t bounds;
    const lh_ui_object_class_t *object_class;
    lh_math_rect_init(&bounds, 0, 0, 32, 16);
    lh_ui_scroll_view_t view;
    lh_ui_scroll_view_init(&view, &bounds, 0);
    lh_ui_button_t button;
    lh_ui_button_init(&button, &bounds, nullptr, 0, nullptr);
    lh_ui_list_t list;
    lh_ui_list_init(&list, &bounds, 0);

    lh_ui_list_set_view(&list, &view);
    object_class = lh_ui_object_get_class(lh_ui_list_get_object_mut(&list));
    lh_ui_list_set_pointer_row(&list, 0, lh_ui_button_get_object_mut(&button));
    lh_ui_list_set_pointer_id(&list, 0, 7);
    lh_ui_list_set_pointer_active(&list, 0, lh_bool_true);
    lh_ui_list_virtual_t source;
    lh_ui_list_set_virtual_source(&list, &source);
    EXPECT_EQ(lh_ui_object_get_class(lh_ui_list_get_object_mut(&list)), object_class);

    EXPECT_EQ(lh_ui_list_get_view(&list), lh_ui_list_get_view_mut(&list));
    EXPECT_EQ(lh_ui_list_get_pointer_row(&list, 0), lh_ui_button_get_object_mut(&button));
    EXPECT_EQ(lh_ui_list_get_pointer_row_mut(&list, 0), lh_ui_button_get_object_mut(&button));
    EXPECT_EQ(lh_ui_list_get_pointer_id(&list, 0), 7);
    EXPECT_TRUE(lh_ui_list_is_pointer_active(&list, 0));
    EXPECT_EQ(lh_ui_list_get_virtual_source(&list), &source);
    EXPECT_EQ(lh_ui_list_get_virtual_source_mut(&list), &source);
    lh_ui_list_set_virtual_source(&list, nullptr);
}
