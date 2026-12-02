extern "C"
{
#include <lh/ui/input.h>
#include <lh/ui/keyboard.h>
#include <lh/ui/scene.h>
#include <lh/ui/text/field.h>
}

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
    lh_u32_t fills[4]{};
    lh_u32_t text_colors[4]{};
    char labels[4]{};
    lh_u8_t fill_count = 0;
    lh_u8_t text_count = 0;
};

void record_fill(void *context, const lh_ui_rect_t *, lh_u32_t color)
{
    auto *log = static_cast<keyboard_paint_log *>(context);
    if (log->fill_count < 4) log->fills[log->fill_count++] = color;
}

void record_text(void *context, const lh_ui_rect_t *, const char *text, lh_u16_t length,
                 lh_u16_t, lh_u32_t color, lh_u8_t)
{
    auto *log = static_cast<keyboard_paint_log *>(context);
    if (log->text_count >= 4 || length == 0) return;
    log->labels[log->text_count] = text[0];
    log->text_colors[log->text_count] = color;
    ++log->text_count;
}

void record_key(void *context, lh_ui_keyboard_t *, lh_u32_t value)
{
    auto *log = static_cast<keyboard_log *>(context);
    log->value = value;
    ++log->calls;
}

void insert_into_field(void *context, lh_ui_keyboard_t *, lh_u32_t value)
{
    lh_ui_text_field_try_insert(static_cast<lh_ui_text_field_t *>(context), value);
}
}

TEST(lh_ui_keyboard, directional_focus_and_accept_emit_the_selected_value)
{
    const lh_ui_keyboard_key_t keys[] = {{"A", 1, 'a'}, {"B", 1, 'b'},
                                         {"C", 1, 'c'}, {"D", 1, 'd'}};
    lh_ui_keyboard_t keyboard;
    lh_ui_rect_t bounds;
    lh_ui_scene_t scene;
    lh_ui_input_t input;
    keyboard_log log;
    lh_ui_rect_set(&bounds, 0, 0, 80, 40);
    ASSERT_TRUE(lh_ui_keyboard_try_init(&keyboard, &bounds, keys, 4, 2, nullptr,
                                         record_key, &log));
    EXPECT_EQ(lh_ui_keyboard_get_object_const(&keyboard),
              lh_ui_keyboard_get_object(&keyboard));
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
    lh_ui_scene_init(&scene, lh_ui_keyboard_get_object(&keyboard));
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, lh_ui_keyboard_get_object(&keyboard)));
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
    const lh_ui_keyboard_key_t keys[] = {{"A", 1, 'a'}, {"B", 1, 'b'},
                                         {"C", 1, 'c'}, {"D", 1, 'd'}};
    lh_ui_keyboard_t keyboard;
    lh_ui_rect_t bounds;
    lh_ui_scene_t scene;
    keyboard_log log;
    lh_ui_rect_set(&bounds, 10, 20, 80, 40);
    ASSERT_TRUE(lh_ui_keyboard_try_init(&keyboard, &bounds, keys, 4, 2, nullptr,
                                         record_key, &log));
    lh_ui_scene_init(&scene, lh_ui_keyboard_get_object(&keyboard));

    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_DOWN, 70, 50));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_UP, 70, 50));

    EXPECT_EQ(lh_ui_keyboard_get_selected_index(&keyboard), 3);
    EXPECT_EQ(log.calls, 1);
    EXPECT_EQ(log.value, 'd');
}

TEST(lh_ui_keyboard, rejects_empty_and_unselectable_grids_and_skips_blank_cells)
{
    const lh_ui_keyboard_key_t keys[] = {{"A", 1, 'a'}, {nullptr, 0, 0},
                                         {"C", 1, 'c'}};
    const lh_ui_keyboard_key_t blank[] = {{nullptr, 0, 0}};
    lh_ui_keyboard_t keyboard;
    lh_ui_rect_t bounds;
    lh_ui_rect_set(&bounds, 0, 0, 60, 30);

    EXPECT_FALSE(lh_ui_keyboard_try_init(&keyboard, &bounds, keys, 0, 2, nullptr,
                                          nullptr, nullptr));
    EXPECT_FALSE(lh_ui_keyboard_try_init(&keyboard, &bounds, blank, 1, 1, nullptr,
                                          nullptr, nullptr));
    ASSERT_TRUE(lh_ui_keyboard_try_init(&keyboard, &bounds, keys, 3, 3, nullptr,
                                         nullptr, nullptr));
    EXPECT_FALSE(lh_ui_keyboard_try_set_selected_index(&keyboard, 1));

    EXPECT_EQ(lh_ui_keyboard_move_focus(lh_ui_keyboard_get_object(&keyboard),
                                       lh_ui_keyboard_get_object(&keyboard),
                                       LH_UI_INPUT_RIGHT),
              lh_ui_keyboard_get_object(&keyboard));
    EXPECT_EQ(lh_ui_keyboard_get_selected_index(&keyboard), 2);
}

TEST(lh_ui_keyboard, composes_with_a_text_field_through_the_application_callback)
{
    const lh_ui_keyboard_key_t keys[] = {{"A", 1, 'A'}};
    lh_ui_keyboard_t keyboard;
    lh_ui_text_field_t field;
    lh_ui_object_t root;
    lh_ui_rect_t bounds;
    lh_ui_scene_t scene;
    lh_ui_input_t input;
    char buffer[8];
    lh_ui_rect_set(&bounds, 0, 0, 80, 16);
    lh_ui_object_init(&root, &bounds);
    ASSERT_TRUE(lh_ui_text_field_try_init(&field, &bounds, buffer, sizeof(buffer), nullptr));
    ASSERT_TRUE(lh_ui_keyboard_try_init(&keyboard, &bounds, keys, 1, 1, nullptr,
                                         insert_into_field, &field));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_text_field_get_object(&field)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_keyboard_get_object(&keyboard)));
    lh_ui_scene_init(&scene, &root);
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, lh_ui_keyboard_get_object(&keyboard)));
    lh_ui_input_init(&input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_ACCEPT);

    lh_ui_scene_update(&scene, &input);

    EXPECT_STREQ(lh_ui_text_field_get_text(&field), "A");
}

TEST(lh_ui_keyboard, paints_the_selected_cell_with_focused_style_colors)
{
    const lh_ui_keyboard_key_t keys[] = {{"A", 1, 'a'}, {"B", 1, 'b'}};
    lh_ui_keyboard_t keyboard;
    lh_ui_style_t style;
    lh_ui_rect_t bounds, viewport;
    lh_ui_scene_t scene;
    lh_ui_painter_t painter;
    lh_ui_painter_ops_t ops{};
    keyboard_paint_log log;
    lh_ui_rect_set(&bounds, 0, 0, 80, 16);
    lh_ui_rect_set(&viewport, 0, 0, 80, 16);
    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFu, 0x506080FFu);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_FOCUSED, 0x506080FFu, 0xFFFFFFFFu);
    ASSERT_TRUE(lh_ui_keyboard_try_init(&keyboard, &bounds, keys, 2, 2, &style,
                                         nullptr, nullptr));
    lh_ui_scene_init(&scene, lh_ui_keyboard_get_object(&keyboard));
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, lh_ui_keyboard_get_object(&keyboard)));
    ops.fill_rect = record_fill;
    ops.draw_text = record_text;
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
