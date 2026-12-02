#include <lh/ui/button.h>
#include <lh/ui/linear/layout.h>
#include <lh/ui/scene.h>
#include <lh/ui/window.h>

#include <gtest/gtest.h>

namespace
{
struct window_paint_state
{
    lh_u8_t fills{};
    lh_u8_t text_calls{};
    lh_u32_t first_fill{};
    const char *text{};
    lh_u16_t length{};
};

struct window_close_state
{
    lh_u8_t calls{};
    lh_ui_scene_t *scene{};
    lh_ui_window_t *window{};
    void *context{};
};

window_paint_state *paint_state;

void
close_window(lh_ui_scene_t *scene, lh_ui_window_t *window, void *context)
{
    auto *state = static_cast<window_close_state *>(context);
    ++state->calls;
    state->scene = scene;
    state->window = window;
    state->context = context;
}

void
clip(void *, const lh_ui_rect_t *)
{
}

void
fill(void *, const lh_ui_rect_t *, lh_u32_t rgba)
{
    if (paint_state->fills == 0)
    {
        paint_state->first_fill = rgba;
    }
    ++paint_state->fills;
}

void
text(void *, const lh_ui_rect_t *, const char *value, lh_u16_t length, lh_u16_t, lh_u32_t, lh_u8_t)
{
    ++paint_state->text_calls;
    paint_state->text = value;
    paint_state->length = length;
}

void
image(void *, const lh_ui_rect_t *, lh_u16_t)
{
}
} // namespace

TEST(lh_ui_window, paints_frame_and_title_and_lays_out_content)
{
    const lh_ui_painter_ops_t ops = {clip, fill, text, nullptr, image};
    lh_ui_style_t style;
    lh_ui_rect_t bounds, row_bounds, viewport;
    lh_ui_window_t window;
    lh_ui_button_t first, second;
    lh_ui_scene_t scene;
    lh_ui_painter_t painter;
    window_paint_state state{};
    paint_state = &state;
    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFu, 0x202030FFu);
    lh_ui_style_set_shadow(&style, 2, 2, 0x00000080u);
    lh_ui_rect_set(&bounds, 0, 0, 64, 40);
    lh_ui_rect_set(&row_bounds, 0, 0, 20, 4);
    lh_ui_window_init(&window, &bounds, "SETTINGS", 8, &style, 1, 8, 2);
    lh_ui_window_set_content_padding(&window, 1, 2, 1, 3);
    lh_ui_button_init(&first, &row_bounds, "SOUND", 5, nullptr);
    lh_ui_button_init(&second, &row_bounds, "VIDEO", 5, nullptr);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_window_get_object_mut(&window),
                                           lh_ui_button_get_object_mut(&first)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_window_get_object_mut(&window),
                                           lh_ui_button_get_object_mut(&second)));
    lh_ui_scene_init(&scene, lh_ui_window_get_object_mut(&window));
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_ui_rect_get_x(lh_ui_object_get_bounds(lh_ui_button_get_object_mut(&first))), 4);
    EXPECT_EQ(lh_ui_rect_get_y(lh_ui_object_get_bounds(lh_ui_button_get_object_mut(&first))), 11);
    EXPECT_EQ(lh_ui_rect_get_width(lh_ui_object_get_bounds(lh_ui_button_get_object_mut(&first))),
              57);
    EXPECT_EQ(lh_ui_rect_get_y(lh_ui_object_get_bounds(lh_ui_button_get_object_mut(&second))), 17);

    lh_ui_rect_set(&viewport, 0, 0, 64, 48);
    lh_ui_painter_init(&painter, &ops, nullptr);
    lh_ui_scene_paint(&scene, &painter, &viewport);
    EXPECT_EQ(state.fills, 7);
    EXPECT_EQ(state.first_fill, 0x00000080u);
    EXPECT_EQ(state.text_calls, 1);
    EXPECT_STREQ(state.text, "SETTINGS");
    EXPECT_EQ(state.length, 8);
}

TEST(lh_ui_window, lays_out_preferred_rows_with_padding_gap_and_constraints)
{
    lh_ui_rect_t bounds, row_bounds;
    lh_ui_window_t window;
    lh_ui_button_t first, second;
    lh_ui_layout_constraints_t constraints;
    const lh_ui_rect_t *first_bounds;
    const lh_ui_rect_t *second_bounds;

    lh_ui_rect_set(&bounds, 0, 0, 40, 32);
    lh_ui_rect_set(&row_bounds, 0, 0, 12, 3);
    lh_ui_window_init(&window, &bounds, "", 0, nullptr, 1, 4, 2);
    lh_ui_window_set_content_padding(&window, 2, 2, 3, 3);
    lh_ui_button_init(&first, &row_bounds, "", 0, nullptr);
    lh_ui_button_init(&second, &row_bounds, "", 0, nullptr);
    lh_ui_layout_constraints_init(&constraints, 34, 6, 34, 7, 0);
    lh_ui_object_change_layout_constraints(lh_ui_button_get_object_mut(&first), &constraints);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_window_get_object_mut(&window),
                                           lh_ui_button_get_object_mut(&first)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_window_get_object_mut(&window),
                                           lh_ui_button_get_object_mut(&second)));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_window_get_object_mut(&window));

    lh_ui_scene_layout(&scene);

    first_bounds = lh_ui_object_get_bounds(lh_ui_button_get_object_mut(&first));
    second_bounds = lh_ui_object_get_bounds(lh_ui_button_get_object_mut(&second));
    EXPECT_EQ(lh_ui_rect_get_x(first_bounds), 4);
    EXPECT_EQ(lh_ui_rect_get_y(first_bounds), 8);
    EXPECT_EQ(lh_ui_rect_get_width(first_bounds), 34);
    EXPECT_EQ(lh_ui_rect_get_height(first_bounds), 6);
    EXPECT_EQ(lh_ui_rect_get_y(second_bounds), 16);
    EXPECT_EQ(lh_ui_rect_get_height(second_bounds), 3);
}

TEST(lh_ui_window, title_drag_captures_from_child_and_stops_on_release)
{
    lh_ui_rect_t window_bounds, child_bounds;
    lh_ui_window_t window;
    lh_ui_button_t title_child;
    lh_ui_scene_t scene;

    lh_ui_rect_set(&window_bounds, 10, 10, 80, 48);
    lh_ui_rect_set(&child_bounds, 0, 0, 24, 8);
    lh_ui_window_init(&window, &window_bounds, "TOOLS", 5, nullptr, 1, 8, 0);
    lh_ui_button_init(&title_child, &child_bounds, "", 0, nullptr);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_window_get_object_mut(&window),
                                           lh_ui_button_get_object_mut(&title_child)));
    lh_ui_scene_init(&scene, lh_ui_window_get_object_mut(&window));

    EXPECT_TRUE(lh_ui_window_is_draggable(&window));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_DOWN, 15, 15));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_MOVE, 22, 20));
    EXPECT_EQ(lh_ui_rect_get_x(lh_ui_object_get_bounds(lh_ui_window_get_object_mut(&window))), 17);
    EXPECT_EQ(lh_ui_rect_get_y(lh_ui_object_get_bounds(lh_ui_window_get_object_mut(&window))), 15);
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_UP, 22, 20));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_MOVE, 30, 30));
    EXPECT_EQ(lh_ui_rect_get_x(lh_ui_object_get_bounds(lh_ui_window_get_object_mut(&window))), 17);
    EXPECT_EQ(lh_ui_rect_get_y(lh_ui_object_get_bounds(lh_ui_window_get_object_mut(&window))), 15);

    lh_ui_window_change_draggable(&window, lh_bool_false);
    EXPECT_FALSE(lh_ui_window_is_draggable(&window));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_DOWN, 18, 18));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_MOVE, 28, 28));
    EXPECT_EQ(lh_ui_rect_get_x(lh_ui_object_get_bounds(lh_ui_window_get_object_mut(&window))), 17);
    EXPECT_EQ(lh_ui_rect_get_y(lh_ui_object_get_bounds(lh_ui_window_get_object_mut(&window))), 15);
}

TEST(lh_ui_window, paints_a_corner_grip_only_when_resizing_is_enabled)
{
    const lh_ui_painter_ops_t ops = {clip, fill, text, nullptr, image};
    lh_ui_rect_t bounds;
    lh_ui_window_t window;
    lh_ui_style_t style;
    lh_ui_painter_t painter;
    window_paint_state state{};
    paint_state = &state;
    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFu, 0x202030FFu);
    lh_ui_rect_set(&bounds, 0, 0, 32, 24);
    lh_ui_window_init(&window, &bounds, "", 0, &style, 1, 0, 0);
    lh_ui_painter_init(&painter, &ops, nullptr);

    lh_ui_window_paint(lh_ui_window_get_object_mut(&window), &painter, &bounds, lh_bool_false);
    EXPECT_EQ(state.fills, 5);
    lh_ui_window_change_resizable(&window, lh_bool_true);
    state.fills = 0;
    lh_ui_window_paint(lh_ui_window_get_object_mut(&window), &painter, &bounds, lh_bool_false);
    EXPECT_EQ(state.fills, 8);
}

TEST(lh_ui_window, optional_corner_resize_captures_clamps_and_relayouts_children)
{
    lh_ui_rect_t window_bounds, child_bounds;
    lh_ui_window_t window;
    lh_ui_linear_layout_t content_layout;
    lh_ui_button_t child;
    lh_ui_scene_t scene;

    lh_ui_rect_set(&window_bounds, 10, 10, 80, 48);
    lh_ui_rect_set(&child_bounds, 0, 0, 20, 8);
    lh_ui_window_init(&window, &window_bounds, "TOOLS", 5, nullptr, 1, 8, 0);
    lh_ui_window_set_resize_minimum_size(&window, 40, 24);
    lh_ui_window_change_resizable(&window, lh_bool_true);
    lh_ui_linear_layout_init(&content_layout, &child_bounds, LH_UI_LAYOUT_COLUMN, 0);
    lh_ui_linear_layout_change_alignment(&content_layout, LH_UI_LAYOUT_ALIGN_STRETCH);
    lh_ui_button_init(&child, &child_bounds, "", 0, nullptr);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&content_layout),
                                           lh_ui_button_get_object_mut(&child)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_window_get_object_mut(&window),
                                           lh_ui_linear_layout_get_object_mut(&content_layout)));
    lh_ui_scene_init(&scene, lh_ui_window_get_object_mut(&window));
    lh_ui_scene_layout(&scene);

    EXPECT_TRUE(lh_ui_window_is_resizable(&window));
    EXPECT_FALSE(lh_ui_window_is_resizing(&window));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_DOWN, 88, 56));
    EXPECT_TRUE(lh_ui_window_is_resizing(&window));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_MOVE, 100, 70));
    EXPECT_EQ(lh_ui_rect_get_width(lh_ui_object_get_bounds(lh_ui_window_get_object_mut(&window))),
              92);
    EXPECT_EQ(lh_ui_rect_get_height(lh_ui_object_get_bounds(lh_ui_window_get_object_mut(&window))),
              62);
    EXPECT_EQ(lh_ui_rect_get_width(lh_ui_object_get_bounds(lh_ui_button_get_object_mut(&child))),
              90);

    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_MOVE, 0, 0));
    EXPECT_EQ(lh_ui_rect_get_width(lh_ui_object_get_bounds(lh_ui_window_get_object_mut(&window))),
              40);
    EXPECT_EQ(lh_ui_rect_get_height(lh_ui_object_get_bounds(lh_ui_window_get_object_mut(&window))),
              24);
    EXPECT_EQ(lh_ui_rect_get_width(lh_ui_object_get_bounds(lh_ui_button_get_object_mut(&child))),
              38);
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_UP, 0, 0));
    EXPECT_FALSE(lh_ui_window_is_resizing(&window));

    lh_ui_window_change_resizable(&window, lh_bool_false);
    EXPECT_FALSE(lh_ui_window_is_resizable(&window));
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_DOWN, 49, 33));
    EXPECT_FALSE(lh_ui_window_is_resizing(&window));
}

TEST(lh_ui_window, close_control_activates_only_on_release_inside)
{
    lh_ui_rect_t bounds;
    lh_ui_window_t window;
    lh_ui_scene_t scene;
    window_close_state state{};

    lh_ui_rect_set(&bounds, 10, 10, 80, 48);
    lh_ui_window_init(&window, &bounds, "TOOLS", 5, nullptr, 1, 8, 0);
    lh_ui_scene_init(&scene, lh_ui_window_get_object_mut(&window));
    lh_ui_window_change_close_callback(&window, close_window, &state);

    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_DOWN, 84, 14));
    EXPECT_EQ(state.calls, 0);
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_MOVE, 20, 20));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_UP, 20, 20));
    EXPECT_EQ(state.calls, 0);

    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 3, LH_UI_POINTER_DOWN, 84, 14));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 3, LH_UI_POINTER_UP, 84, 14));
    EXPECT_EQ(state.calls, 1);
    EXPECT_EQ(state.scene, &scene);
    EXPECT_EQ(state.window, &window);
    EXPECT_EQ(state.context, &state);
}

TEST(lh_ui_window, close_control_cancel_does_not_activate)
{
    lh_ui_rect_t bounds;
    lh_ui_window_t window;
    lh_ui_scene_t scene;
    window_close_state state{};

    lh_ui_rect_set(&bounds, 10, 10, 80, 48);
    lh_ui_window_init(&window, &bounds, "TOOLS", 5, nullptr, 1, 8, 0);
    lh_ui_window_change_close_callback(&window, close_window, &state);
    lh_ui_scene_init(&scene, lh_ui_window_get_object_mut(&window));

    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 4, LH_UI_POINTER_DOWN, 84, 14));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 4, LH_UI_POINTER_CANCEL, 84, 14));
    EXPECT_EQ(state.calls, 0);
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 4, LH_UI_POINTER_DOWN, 84, 14));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 4, LH_UI_POINTER_UP, 84, 14));
    EXPECT_EQ(state.calls, 1);
}

TEST(lh_ui_window, close_control_paints_a_title_bar_glyph)
{
    const lh_ui_painter_ops_t ops = {clip, fill, text, nullptr, image};
    lh_ui_rect_t bounds, viewport;
    lh_ui_window_t window;
    lh_ui_style_t style;
    lh_ui_scene_t scene;
    lh_ui_painter_t painter;
    window_paint_state state{};
    window_close_state close_state{};
    paint_state = &state;
    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFu, 0x202030FFu);
    lh_ui_rect_set(&bounds, 0, 0, 64, 32);
    lh_ui_window_init(&window, &bounds, "TOOLS", 5, &style, 1, 8, 0);
    lh_ui_window_change_close_callback(&window, close_window, &close_state);
    lh_ui_scene_init(&scene, lh_ui_window_get_object_mut(&window));
    lh_ui_rect_set(&viewport, 0, 0, 64, 32);
    lh_ui_painter_init(&painter, &ops, nullptr);

    lh_ui_scene_paint(&scene, &painter, &viewport);

    EXPECT_EQ(state.text_calls, 2);
    EXPECT_STREQ(state.text, "X");
}
