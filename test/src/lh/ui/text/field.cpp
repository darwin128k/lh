#include <lh/ui/scene.h>
#include <lh/ui/text/field.h>

#include <gtest/gtest.h>

TEST(lh_ui_text_field, exposes_accessors_for_its_borrowed_buffer_state)
{
    char replacement_buffer[6] = "hello";
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 80, 16);
    lh_ui_text_field_t field;
    char initial_buffer[8];
    ASSERT_TRUE(lh_ui_text_field_try_init(&field, &bounds, initial_buffer, sizeof(initial_buffer),
                                          nullptr));

    EXPECT_EQ(lh_ui_text_field_get_buffer_mut(&field), initial_buffer);
    EXPECT_EQ(lh_ui_text_field_get_capacity(&field), sizeof(initial_buffer));
    EXPECT_EQ(lh_ui_text_field_get_length(&field), 0);
    EXPECT_EQ(lh_ui_text_field_get_cursor(&field), 0);

    lh_ui_text_field_set_buffer(&field, replacement_buffer);
    lh_ui_text_field_set_capacity(&field, sizeof(replacement_buffer));
    lh_ui_text_field_set_length(&field, 5);
    lh_ui_text_field_set_cursor(&field, 5);

    EXPECT_EQ(lh_ui_text_field_get_text(&field), replacement_buffer);
    EXPECT_EQ(lh_ui_text_field_get_capacity(&field), sizeof(replacement_buffer));
    EXPECT_EQ(lh_ui_text_field_get_length(&field), 5);
    EXPECT_EQ(lh_ui_text_field_get_cursor(&field), 5);
    EXPECT_EQ(lh_ui_text_field_get_object_const(&field), lh_ui_text_field_get_object_mut(&field));
}

struct lh_ui_text_field_paint_probe
{
    char text[2][16]{};
    lh_s16_t x[2]{};
    lh_u16_t length[2]{};
    lh_u8_t draws = 0;
};

static void
lh_test_ui_text_field_fill(void *, const lh_math_rect_t *, lh_u32_t)
{
}

static void
lh_test_ui_text_field_draw(void *context, const lh_math_rect_t *bounds, const char *text,
                           lh_u16_t length, lh_u16_t, lh_u32_t, lh_u8_t)
{
    auto *probe = static_cast<lh_ui_text_field_paint_probe *>(context);
    if (probe->draws >= 2)
    {
        return;
    }
    lh_u8_t index = probe->draws++;
    probe->x[index] = lh_math_rect_get_x(bounds);
    probe->length[index] = length;
    for (lh_u16_t i = 0; i < length && i < sizeof(probe->text[index]) - 1; ++i)
    {
        probe->text[index][i] = text[i];
    }
}

static lh_bool_t
lh_test_ui_text_field_measure(void *, const char *text, lh_u16_t length, lh_u16_t, lh_u16_t *width,
                              lh_u16_t *height)
{
    lh_u16_t characters = 0;
    for (lh_u16_t i = 0; i < length; ++i)
    {
        if (((lh_u8_t)text[i] & 0xC0u) != 0x80u)
        {
            ++characters;
        }
    }
    *width = (lh_u16_t)(characters * 8u);
    *height = 8;
    return lh_bool_true;
}

TEST(lh_ui_text_field, edits_utf8_at_scalar_boundaries_without_allocating)
{
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 80, 16);
    lh_ui_text_field_t field;
    char buffer[8];
    ASSERT_TRUE(lh_ui_text_field_try_init(&field, &bounds, buffer, sizeof(buffer), nullptr));

    ASSERT_TRUE(lh_ui_text_field_try_insert(&field, 'A'));
    ASSERT_TRUE(lh_ui_text_field_try_insert(&field, 0x1F642u));
    ASSERT_TRUE(lh_ui_text_field_try_insert(&field, 'B'));
    EXPECT_STREQ(lh_ui_text_field_get_text(&field), "A\xF0\x9F\x99\x82"
                                                    "B");
    EXPECT_EQ(lh_ui_text_field_get_length(&field), 6);
    EXPECT_EQ(lh_ui_text_field_get_cursor(&field), 6);

    lh_ui_input_t input;
    lh_ui_input_init(&input);
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_text_field_get_object_mut(&field));
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, lh_ui_text_field_get_object_mut(&field)));
    lh_ui_input_set_text_action_v(&input, LH_UI_TEXT_ACTION_LEFT);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_text_field_get_cursor(&field), 5);
    ASSERT_TRUE(lh_ui_text_field_try_insert(&field, 'x'));
    EXPECT_STREQ(lh_ui_text_field_get_text(&field), "A\xF0\x9F\x99\x82"
                                                    "xB");

    lh_ui_input_set_text_action_v(&input, LH_UI_TEXT_ACTION_BACKSPACE);
    lh_ui_scene_update(&scene, &input);
    EXPECT_STREQ(lh_ui_text_field_get_text(&field), "A\xF0\x9F\x99\x82"
                                                    "B");
    lh_ui_input_set_text_action_v(&input, LH_UI_TEXT_ACTION_DELETE);
    lh_ui_scene_update(&scene, &input);
    EXPECT_STREQ(lh_ui_text_field_get_text(&field), "A\xF0\x9F\x99\x82");
    EXPECT_EQ(lh_ui_text_field_get_cursor(&field), 5);

    lh_ui_input_set_text_action_v(&input, LH_UI_TEXT_ACTION_HOME);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_text_field_get_cursor(&field), 0);
    lh_ui_input_set_text_action_v(&input, LH_UI_TEXT_ACTION_END);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_text_field_get_cursor(&field), 5);
    EXPECT_FALSE(lh_ui_text_field_try_insert(&field, 0xD800u));
    EXPECT_FALSE(lh_ui_text_field_try_insert(&field, 0x110000u));
    EXPECT_FALSE(lh_ui_text_field_try_insert(&field, 0x80u));
    EXPECT_FALSE(lh_ui_text_field_try_insert(&field, 0x9Fu));
    ASSERT_TRUE(lh_ui_text_field_try_insert(&field, 'z'));
    ASSERT_TRUE(lh_ui_text_field_try_insert(&field, 'q'));
    EXPECT_FALSE(lh_ui_text_field_try_insert(&field, 'w'));
}

TEST(lh_ui_text_field, rejects_invalid_utf8_and_non_boundary_cursor_positions)
{
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 80, 16);
    lh_ui_text_field_t field;
    char buffer[12];
    ASSERT_TRUE(lh_ui_text_field_try_init(&field, &bounds, buffer, sizeof(buffer), nullptr));
    ASSERT_TRUE(lh_ui_text_field_try_set_text(&field, "ok", 2));

    const char invalid[] = {static_cast<char>(0xC0), static_cast<char>(0x80)};
    EXPECT_FALSE(lh_ui_text_field_try_set_text(&field, invalid, sizeof(invalid)));
    EXPECT_FALSE(lh_ui_text_field_try_set_text(&field, "123456789012", 12));
    EXPECT_STREQ(lh_ui_text_field_get_text(&field), "ok");
    EXPECT_FALSE(lh_ui_text_field_try_set_cursor(&field, 3));
    EXPECT_TRUE(lh_ui_text_field_try_set_text(&field,
                                              "A\xF0\x9F\x99\x82"
                                              "B",
                                              6));
    EXPECT_FALSE(lh_ui_text_field_try_set_cursor(&field, 2));
    EXPECT_TRUE(lh_ui_text_field_try_set_cursor(&field, 5));
    EXPECT_EQ(lh_ui_text_field_get_cursor(&field), 5);
}

TEST(lh_ui_text_field, consumes_horizontal_navigation_before_scene_focus_traversal)
{
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 80, 16);
    lh_ui_object_t root;
    lh_ui_object_init(&root, &bounds);
    lh_ui_text_field_t field;
    char buffer[8];
    ASSERT_TRUE(lh_ui_text_field_try_init(&field, &bounds, buffer, sizeof(buffer), nullptr));
    lh_ui_object_t sibling;
    lh_ui_object_init(&sibling, &bounds);
    lh_ui_object_set_focusable(&sibling, lh_bool_true);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_text_field_get_object_mut(&field)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &sibling));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, &root);
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, lh_ui_text_field_get_object_mut(&field)));
    ASSERT_TRUE(lh_ui_text_field_try_insert(&field, 'a'));
    lh_ui_input_t input;
    lh_ui_input_init(&input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_LEFT);
    lh_ui_input_set_held(&input, LH_UI_INPUT_LEFT);
    lh_ui_input_set_text_action_v(&input, LH_UI_TEXT_ACTION_LEFT);

    lh_ui_scene_update(&scene, &input);

    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_text_field_get_object_mut(&field));
    EXPECT_EQ(lh_ui_text_field_get_cursor(&field), 0);
}

TEST(lh_ui_text_field, receives_text_and_edit_actions_through_the_focused_scene)
{
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 80, 16);
    lh_ui_text_field_t field;
    char buffer[8];
    ASSERT_TRUE(lh_ui_text_field_try_init(&field, &bounds, buffer, sizeof(buffer), nullptr));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_text_field_get_object_mut(&field));
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, lh_ui_text_field_get_object_mut(&field)));

    ASSERT_TRUE(lh_ui_scene_try_text_input(&scene, 'o'));
    ASSERT_TRUE(lh_ui_scene_try_text_input(&scene, 'k'));
    EXPECT_STREQ(lh_ui_text_field_get_text(&field), "ok");
    EXPECT_EQ(lh_ui_text_field_get_cursor(&field), 2);
    ASSERT_TRUE(lh_ui_scene_try_text_action(&scene, LH_UI_TEXT_ACTION_BACKSPACE));

    EXPECT_STREQ(lh_ui_text_field_get_text(&field), "o");
    EXPECT_EQ(lh_ui_text_field_get_cursor(&field), 1);
}

TEST(lh_ui_text_field, scrolls_the_visible_utf8_suffix_to_keep_the_caret_in_bounds)
{
    lh_ui_painter_ops_t ops{};
    lh_ui_text_field_paint_probe probe{};
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 10, 10, 32, 8);
    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_text(&style, 0, LH_UI_TEXT_ALIGN_LEFT);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFu, 0x000000FFu);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_FOCUSED, 0xFFFFFFFFu, 0x000000FFu);
    lh_ui_text_field_t field;
    char buffer[16];
    ASSERT_TRUE(lh_ui_text_field_try_init(&field, &bounds, buffer, sizeof(buffer), &style));
    ASSERT_TRUE(lh_ui_text_field_try_set_text(&field, "ABCDEFGHIJK", 11));
    ops.fill_rect = lh_test_ui_text_field_fill;
    ops.draw_text = lh_test_ui_text_field_draw;
    ops.measure_text = lh_test_ui_text_field_measure;
    lh_ui_painter_t painter;
    lh_ui_painter_init(&painter, &ops, &probe);

    lh_ui_text_field_paint(lh_ui_text_field_get_object_mut(&field), &painter, &bounds,
                           lh_bool_true);

    ASSERT_EQ(probe.draws, 2);
    EXPECT_STREQ(probe.text[0], "IJK");
    EXPECT_EQ(probe.x[0], 10);
    EXPECT_STREQ(probe.text[1], "_");
    EXPECT_EQ(probe.x[1], 34);
}

/* The field is a box: its style's border along the edges, the text and the caret
   inside the border and the padding, and its measured size counting both. */
TEST(lh_ui_text_field, draws_inside_its_border_and_measures_it)
{
    lh_ui_painter_ops_t ops{};
    lh_ui_text_field_paint_probe probe{};
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 10, 10, 64, 16);
    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_text(&style, 0, LH_UI_TEXT_ALIGN_LEFT);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFu, 0x000000FFu);
    lh_ui_style_set_border(&style, 2, 0x808080FFu);
    lh_ui_style_set_padding(&style, 1, 1, 1, 3);
    lh_ui_text_field_t field;
    char buffer[16];
    ASSERT_TRUE(lh_ui_text_field_try_init(&field, &bounds, buffer, sizeof(buffer), &style));
    ASSERT_TRUE(lh_ui_text_field_try_set_text(&field, "AB", 2));
    ops.fill_rect = lh_test_ui_text_field_fill;
    ops.draw_text = lh_test_ui_text_field_draw;
    ops.measure_text = lh_test_ui_text_field_measure;
    lh_ui_painter_t painter;
    lh_ui_painter_init(&painter, &ops, &probe);

    lh_ui_text_field_paint(lh_ui_text_field_get_object_mut(&field), &painter, &bounds,
                           lh_bool_false);
    ASSERT_EQ(probe.draws, 1);
    EXPECT_STREQ(probe.text[0], "AB");
    EXPECT_EQ(probe.x[0], 15);

    ASSERT_TRUE(lh_ui_text_field_measure(&field, &painter));
    /* 16 of text, 2 + 3 and 2 + 1 across; 8 of text, 2 + 1 and 2 + 1 down. */
    EXPECT_EQ(lh_ui_object_get_preferred_width(lh_ui_text_field_get_object_mut(&field)), 24);
    EXPECT_EQ(lh_ui_object_get_preferred_height(lh_ui_text_field_get_object_mut(&field)), 14);
}
