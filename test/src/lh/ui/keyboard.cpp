#include <lh/ui/input.h>
#include <lh/ui/keyboard.h>
#include <lh/ui/scene.h>
#include <lh/ui/text/field.h>

#include <gtest/gtest.h>

namespace
{
struct keyboard_log
{
    lh_u32_t value = 0;
    lh_u8_t calls = 0;
};

struct keyboard_paint_log
{
    lh_math_rect_t fill_rects[4]{};
    lh_math_rect_t text_rects[4]{};
    lh_u32_t fills[4]{};
    lh_u32_t text_colors[4]{};
    char labels[4]{};
    lh_u8_t fill_count = 0;
    lh_u8_t text_count = 0;
};

void
record_fill(void *context, const lh_math_rect_t *rect, lh_u32_t color)
{
    auto *log = static_cast<keyboard_paint_log *>(context);
    if (log->fill_count < 4)
    {
        log->fill_rects[log->fill_count] = *rect;
        log->fills[log->fill_count++] = color;
    }
}

void
record_text(void *context, const lh_math_rect_t *rect, const char *text, lh_u16_t length, lh_u16_t,
            lh_u32_t color, lh_u8_t)
{
    auto *log = static_cast<keyboard_paint_log *>(context);
    if (log->text_count >= 4 || length == 0)
    {
        return;
    }
    log->text_rects[log->text_count] = *rect;
    log->labels[log->text_count] = text[0];
    log->text_colors[log->text_count] = color;
    ++log->text_count;
}

void
record_key(void *context, lh_ui_keyboard_t *, lh_u32_t value)
{
    auto *log = static_cast<keyboard_log *>(context);
    log->value = value;
    ++log->calls;
}

void
insert_into_field(void *context, lh_ui_keyboard_t *, lh_u32_t value)
{
    lh_ui_text_field_try_insert(static_cast<lh_ui_text_field_t *>(context), value);
}
} // namespace

TEST(lh_ui_keyboard, directional_focus_and_accept_emit_the_selected_value)
{
    const lh_ui_keyboard_key_t keys[] = {
        {"A", 1, 'a'}, {"B", 1, 'b'}, {"C", 1, 'c'}, {"D", 1, 'd'}};
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 80, 40);
    keyboard_log log;
    lh_ui_keyboard_t keyboard;
    ASSERT_TRUE(lh_ui_keyboard_try_init(&keyboard, &bounds, keys, 4, 2, nullptr, record_key, &log));
    EXPECT_EQ(lh_ui_keyboard_get_object_const(&keyboard), lh_ui_keyboard_get_object_mut(&keyboard));
    EXPECT_EQ(lh_ui_keyboard_get_keys(&keyboard), keys);
    EXPECT_EQ(lh_ui_keyboard_get_activate(&keyboard), record_key);
    EXPECT_EQ(lh_ui_keyboard_get_context(&keyboard), &log);
    EXPECT_EQ(lh_ui_keyboard_get_key_count(&keyboard), 4);
    EXPECT_EQ(lh_ui_keyboard_get_columns(&keyboard), 2);
    lh_ui_keyboard_set_keys(&keyboard, keys);
    lh_ui_keyboard_set_activate(&keyboard, record_key);
    lh_ui_keyboard_set_context(&keyboard, &log);
    lh_ui_keyboard_set_key_count(&keyboard, 4);
    lh_ui_keyboard_set_columns(&keyboard, 2);
    lh_ui_keyboard_set_selected_index(&keyboard, 0);
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_keyboard_get_object_mut(&keyboard));
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, lh_ui_keyboard_get_object_mut(&keyboard)));
    lh_ui_input_t input;
    lh_ui_input_init(&input);

    lh_ui_input_set_pressed(&input, LH_UI_INPUT_RIGHT);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_keyboard_get_selected_index(&keyboard), 1);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_DOWN);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_keyboard_get_selected_index(&keyboard), 3);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_ACCEPT);
    lh_ui_scene_update(&scene, &input);

    EXPECT_EQ(log.calls, 1);
    EXPECT_EQ(log.value, 'd');
}

TEST(lh_ui_keyboard, pointer_selects_and_activates_a_cell)
{
    const lh_ui_keyboard_key_t keys[] = {
        {"A", 1, 'a'}, {"B", 1, 'b'}, {"C", 1, 'c'}, {"D", 1, 'd'}};
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 10, 20, 80, 40);
    keyboard_log log;
    lh_ui_keyboard_t keyboard;
    ASSERT_TRUE(lh_ui_keyboard_try_init(&keyboard, &bounds, keys, 4, 2, nullptr, record_key, &log));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_keyboard_get_object_mut(&keyboard));

    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_DOWN, 70, 50));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_UP, 70, 50));

    EXPECT_EQ(lh_ui_keyboard_get_selected_index(&keyboard), 3);
    EXPECT_EQ(log.calls, 1);
    EXPECT_EQ(log.value, 'd');
}

TEST(lh_ui_keyboard, rejects_empty_and_unselectable_grids_and_skips_blank_cells)
{
    const lh_ui_keyboard_key_t keys[] = {{"A", 1, 'a'}, {nullptr, 0, 0}, {"C", 1, 'c'}};
    const lh_ui_keyboard_key_t blank[] = {{nullptr, 0, 0}};
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 60, 30);

    lh_ui_keyboard_t keyboard;
    EXPECT_FALSE(
        lh_ui_keyboard_try_init(&keyboard, &bounds, keys, 0, 2, nullptr, nullptr, nullptr));
    EXPECT_FALSE(
        lh_ui_keyboard_try_init(&keyboard, &bounds, blank, 1, 1, nullptr, nullptr, nullptr));
    ASSERT_TRUE(lh_ui_keyboard_try_init(&keyboard, &bounds, keys, 3, 3, nullptr, nullptr, nullptr));
    EXPECT_FALSE(lh_ui_keyboard_try_set_selected_index(&keyboard, 1));

    EXPECT_EQ(lh_ui_keyboard_move_focus(lh_ui_keyboard_get_object_mut(&keyboard),
                                        lh_ui_keyboard_get_object_mut(&keyboard),
                                        LH_UI_INPUT_RIGHT),
              lh_ui_keyboard_get_object_mut(&keyboard));
    EXPECT_EQ(lh_ui_keyboard_get_selected_index(&keyboard), 2);
}

TEST(lh_ui_keyboard, composes_with_a_text_field_through_the_application_callback)
{
    const lh_ui_keyboard_key_t keys[] = {{"A", 1, 'A'}};
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 80, 16);
    lh_ui_object_t root;
    lh_ui_object_init(&root, &bounds);
    lh_ui_text_field_t field;
    char buffer[8];
    ASSERT_TRUE(lh_ui_text_field_try_init(&field, &bounds, buffer, sizeof(buffer), nullptr));
    lh_ui_keyboard_t keyboard;
    ASSERT_TRUE(lh_ui_keyboard_try_init(&keyboard, &bounds, keys, 1, 1, nullptr, insert_into_field,
                                        &field));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_text_field_get_object_mut(&field)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_keyboard_get_object_mut(&keyboard)));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, &root);
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, lh_ui_keyboard_get_object_mut(&keyboard)));
    lh_ui_input_t input;
    lh_ui_input_init(&input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_ACCEPT);

    lh_ui_scene_update(&scene, &input);

    EXPECT_STREQ(lh_ui_text_field_get_text(&field), "A");
}

TEST(lh_ui_keyboard, paints_the_selected_key_with_focused_key_style_colors)
{
    const lh_ui_keyboard_key_t keys[] = {{"A", 1, 'a'}, {"B", 1, 'b'}};
    lh_math_rect_t bounds, viewport;
    lh_ui_painter_ops_t ops{};
    keyboard_paint_log log;
    lh_math_rect_init(&bounds, 0, 0, 80, 16);
    lh_math_rect_init(&viewport, 0, 0, 80, 16);
    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFu, 0x506080FFu);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_FOCUSED, 0x506080FFu, 0xFFFFFFFFu);
    lh_ui_style_t box;
    lh_ui_style_init(&box);
    lh_ui_keyboard_t keyboard;
    ASSERT_TRUE(lh_ui_keyboard_try_init(&keyboard, &bounds, keys, 2, 2, &box, nullptr, nullptr));
    lh_ui_keyboard_set_key_style(&keyboard, &style);
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_keyboard_get_object_mut(&keyboard));
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, lh_ui_keyboard_get_object_mut(&keyboard)));
    ops.fill_rect = record_fill;
    ops.draw_text = record_text;
    lh_ui_painter_t painter;
    lh_ui_painter_init(&painter, &ops, &log);

    lh_ui_scene_paint(&scene, &painter, &viewport);

    ASSERT_EQ(log.fill_count, 2);
    EXPECT_EQ(log.fills[0], 0xFFFFFFFFu);
    EXPECT_EQ(log.fills[1], 0x506080FFu);
    ASSERT_EQ(log.text_count, 2);
    EXPECT_EQ(log.labels[0], 'A');
    EXPECT_EQ(log.labels[1], 'B');
    EXPECT_EQ(log.text_colors[0], 0x506080FFu);
    EXPECT_EQ(log.text_colors[1], 0xFFFFFFFFu);
}

TEST(lh_ui_keyboard, key_style_starts_empty_and_a_change_repaints_only_when_it_differs)
{
    const lh_ui_keyboard_key_t keys[] = {{"A", 1, 'a'}};
    lh_math_rect_t bounds, viewport, storage[2];
    lh_math_rect_init(&bounds, 0, 0, 40, 20);
    lh_math_rect_init(&viewport, 0, 0, 64, 48);
    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_keyboard_t keyboard;
    ASSERT_TRUE(lh_ui_keyboard_try_init(&keyboard, &bounds, keys, 1, 1, nullptr, nullptr, nullptr));
    EXPECT_EQ(lh_ui_keyboard_get_key_style(&keyboard), nullptr);
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_keyboard_get_object_mut(&keyboard));
    lh_ui_damage_t damage;
    lh_ui_damage_init(&damage, storage, 2, &viewport);
    lh_ui_scene_set_damage(&scene, &damage);
    lh_ui_damage_clear(&damage);

    lh_ui_keyboard_change_key_style(&keyboard, nullptr);
    EXPECT_EQ(lh_ui_damage_get_size(&damage), 0);
    lh_ui_keyboard_change_key_style(&keyboard, &style);
    EXPECT_EQ(lh_ui_keyboard_get_key_style(&keyboard), &style);
    EXPECT_EQ(lh_ui_damage_get_size(&damage), 1);
    lh_ui_keyboard_set_key_style(&keyboard, nullptr);
    EXPECT_EQ(lh_ui_keyboard_get_key_style(&keyboard), nullptr);
}

TEST(lh_ui_keyboard, content_is_the_box_less_border_and_padding_or_the_bounds_without_style)
{
    const lh_ui_keyboard_key_t keys[] = {{"A", 1, 'a'}};
    lh_math_rect_t bounds, content;
    lh_math_rect_init(&bounds, 10, 20, 100, 50);
    lh_ui_keyboard_t keyboard;
    ASSERT_TRUE(lh_ui_keyboard_try_init(&keyboard, &bounds, keys, 1, 1, nullptr, nullptr, nullptr));

    lh_ui_keyboard_get_content(&keyboard, &bounds, &content);
    EXPECT_EQ(lh_math_rect_get_x(&content), 10);
    EXPECT_EQ(lh_math_rect_get_width(&content), 100);

    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_border(&style, 2, 0x000000FFu);
    lh_ui_style_set_padding(&style, 1, 3, 5, 7);
    lh_ui_object_set_style(lh_ui_keyboard_get_object_mut(&keyboard), &style);
    lh_ui_keyboard_get_content(&keyboard, &bounds, &content);
    EXPECT_EQ(lh_math_rect_get_x(&content), 19);
    EXPECT_EQ(lh_math_rect_get_y(&content), 23);
    EXPECT_EQ(lh_math_rect_get_width(&content), 86);
    EXPECT_EQ(lh_math_rect_get_height(&content), 40);
}

TEST(lh_ui_keyboard, key_bounds_tile_the_content_and_fail_for_an_empty_cell)
{
    const lh_ui_keyboard_key_t keys[] = {{"A", 1, 'a'}, {"B", 1, 'b'}, {"C", 1, 'c'}};
    lh_math_rect_t bounds, content, key;
    lh_math_rect_init(&bounds, 0, 0, 10, 10);
    lh_ui_keyboard_t keyboard;
    ASSERT_TRUE(lh_ui_keyboard_try_init(&keyboard, &bounds, keys, 3, 2, nullptr, nullptr, nullptr));
    lh_math_rect_init(&content, 5, 6, 11, 9);

    ASSERT_TRUE(lh_ui_keyboard_try_get_key_bounds(&keyboard, &content, 0, &key));
    EXPECT_EQ(lh_math_rect_get_x(&key), 5);
    EXPECT_EQ(lh_math_rect_get_y(&key), 6);
    EXPECT_EQ(lh_math_rect_get_width(&key), 5);
    EXPECT_EQ(lh_math_rect_get_height(&key), 4);
    ASSERT_TRUE(lh_ui_keyboard_try_get_key_bounds(&keyboard, &content, 1, &key));
    EXPECT_EQ(lh_math_rect_get_x(&key), 10);
    EXPECT_EQ(lh_math_rect_get_width(&key), 6);
    ASSERT_TRUE(lh_ui_keyboard_try_get_key_bounds(&keyboard, &content, 2, &key));
    EXPECT_EQ(lh_math_rect_get_x(&key), 5);
    EXPECT_EQ(lh_math_rect_get_y(&key), 10);
    EXPECT_EQ(lh_math_rect_get_height(&key), 5);

    lh_math_rect_init(&content, 5, 6, 1, 9);
    lh_math_rect_init(&key, 1, 2, 3, 4);
    EXPECT_FALSE(lh_ui_keyboard_try_get_key_bounds(&keyboard, &content, 0, &key));
    EXPECT_EQ(lh_math_rect_get_x(&key), 1);
    EXPECT_TRUE(lh_ui_keyboard_try_get_key_bounds(&keyboard, &content, 1, &key));
}

TEST(lh_ui_keyboard, paints_its_box_then_keys_inside_border_and_padding)
{
    const lh_ui_keyboard_key_t keys[] = {{"A", 1, 'a'}};
    lh_math_rect_t bounds, viewport;
    lh_ui_painter_ops_t ops{};
    keyboard_paint_log log;
    lh_math_rect_init(&bounds, 0, 0, 60, 30);
    lh_math_rect_init(&viewport, 0, 0, 60, 30);
    lh_ui_style_t box;
    lh_ui_style_init(&box);
    lh_ui_style_set_colors(&box, LH_UI_STYLE_STATE_NORMAL, 0, 0x202020FFu);
    lh_ui_style_set_padding(&box, 4, 4, 4, 4);
    lh_ui_style_t key;
    lh_ui_style_init(&key);
    lh_ui_style_set_colors(&key, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFu, 0x404040FFu);
    lh_ui_style_set_padding(&key, 2, 2, 2, 2);
    lh_ui_keyboard_t keyboard;
    ASSERT_TRUE(lh_ui_keyboard_try_init(&keyboard, &bounds, keys, 1, 1, &box, nullptr, nullptr));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_keyboard_get_object_mut(&keyboard));
    ops.fill_rect = record_fill;
    ops.draw_text = record_text;
    lh_ui_painter_t painter;
    lh_ui_painter_init(&painter, &ops, &log);

    lh_ui_scene_paint(&scene, &painter, &viewport);
    ASSERT_EQ(log.fill_count, 1);
    EXPECT_EQ(log.fills[0], 0x202020FFu);
    EXPECT_EQ(log.text_count, 0);

    lh_ui_keyboard_set_key_style(&keyboard, &key);
    log = keyboard_paint_log{};
    lh_ui_scene_paint(&scene, &painter, &viewport);
    ASSERT_EQ(log.fill_count, 2);
    EXPECT_EQ(log.fills[1], 0x404040FFu);
    EXPECT_EQ(lh_math_rect_get_x(&log.fill_rects[1]), 4);
    EXPECT_EQ(lh_math_rect_get_width(&log.fill_rects[1]), 52);
    ASSERT_EQ(log.text_count, 1);
    EXPECT_EQ(lh_math_rect_get_x(&log.text_rects[0]), 6);
    EXPECT_EQ(lh_math_rect_get_y(&log.text_rects[0]), 6);
    EXPECT_EQ(lh_math_rect_get_width(&log.text_rects[0]), 48);
    EXPECT_EQ(log.text_colors[0], 0xFFFFFFFFu);
}

TEST(lh_ui_keyboard, pointer_finds_keys_in_the_content_of_its_box)
{
    const lh_ui_keyboard_key_t keys[] = {{"A", 1, 'a'}, {"B", 1, 'b'}};
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 100, 20);
    lh_ui_style_t box;
    lh_ui_style_init(&box);
    lh_ui_style_set_padding(&box, 0, 0, 0, 60);
    keyboard_log log;
    lh_ui_keyboard_t keyboard;
    ASSERT_TRUE(lh_ui_keyboard_try_init(&keyboard, &bounds, keys, 2, 2, &box, record_key, &log));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_keyboard_get_object_mut(&keyboard));

    /* Without the box, x 70 would be the second key; inside it, it is the first. */
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_DOWN, 70, 10));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_UP, 70, 10));
    EXPECT_EQ(log.value, 'a');
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_DOWN, 90, 10));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_UP, 90, 10));
    EXPECT_EQ(log.value, 'b');
}

TEST(lh_ui_keyboard, find_key_answers_the_cell_under_a_point_as_the_paint_lays_it)
{
    const lh_ui_keyboard_key_t keys[] = {{"A", 1, 'a'}, {nullptr, 0, 0}, {"C", 1, 'c'}};
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 10, 10);
    lh_ui_keyboard_t keyboard;
    ASSERT_TRUE(lh_ui_keyboard_try_init(&keyboard, &bounds, keys, 3, 2, nullptr, nullptr, nullptr));
    lh_math_rect_t content;
    lh_math_rect_init(&content, 5, 6, 11, 9);
    lh_math_point_t point;
    lh_u8_t index = 9;

    lh_math_point_init(&point, 9, 9);
    ASSERT_TRUE(lh_ui_keyboard_try_find_key(&keyboard, &content, point, &index));
    EXPECT_EQ(index, 0);
    lh_math_point_init(&point, 10, 6);
    ASSERT_TRUE(lh_ui_keyboard_try_find_key(&keyboard, &content, point, &index));
    EXPECT_EQ(index, 1);
    lh_math_point_init(&point, 5, 14);
    ASSERT_TRUE(lh_ui_keyboard_try_find_key(&keyboard, &content, point, &index));
    EXPECT_EQ(index, 2);

    /* The empty cell after the last key and a point outside find nothing. */
    index = 9;
    lh_math_point_init(&point, 12, 12);
    EXPECT_FALSE(lh_ui_keyboard_try_find_key(&keyboard, &content, point, &index));
    lh_math_point_init(&point, 4, 6);
    EXPECT_FALSE(lh_ui_keyboard_try_find_key(&keyboard, &content, point, &index));
    EXPECT_EQ(index, 9);
}
