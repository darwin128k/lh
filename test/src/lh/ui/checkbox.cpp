#include <lh/ui/checkbox.h>
#include <lh/ui/input.h>
#include <lh/ui/painter/soft.h>
#include <lh/ui/scene.h>

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace
{
struct change_state
{
    int count;
    lh_bool_t checked;
};

void
checkbox_changed(void *context, lh_ui_checkbox_t *, lh_bool_t checked)
{
    auto *state = static_cast<change_state *>(context);
    ++state->count;
    state->checked = checked;
}

struct paint_trace
{
    std::vector<std::string> texts;
    std::vector<lh_math_rect_t> bounds;
    int fills = 0;
};

void
checkbox_fill(void *context, const lh_math_rect_t *, lh_u32_t)
{
    ++static_cast<paint_trace *>(context)->fills;
}

void
checkbox_text(void *context, const lh_math_rect_t *bounds, const char *text, lh_u16_t length,
              lh_u16_t, lh_u32_t, lh_u8_t)
{
    auto *trace = static_cast<paint_trace *>(context);
    trace->texts.emplace_back(text, length);
    trace->bounds.push_back(*bounds);
}

lh_bool_t
checkbox_measure(void *, const char *, lh_u16_t length, lh_u16_t, lh_u16_t *width, lh_u16_t *height)
{
    *width = static_cast<lh_u16_t>(length * 8);
    *height = 8;
    return lh_bool_true;
}
} // namespace

TEST(lh_ui_checkbox, semantic_accept_toggles_and_notifies_after_value_change)
{
    lh_math_rect_t root_bounds, checkbox_bounds;
    lh_ui_object_t root;
    lh_ui_checkbox_t checkbox;
    lh_ui_scene_t scene;
    lh_ui_input_t input{};
    change_state state{};

    lh_math_rect_init(&root_bounds, 0, 0, 80, 32);
    lh_math_rect_init(&checkbox_bounds, 0, 0, 64, 16);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_checkbox_init(&checkbox, &checkbox_bounds, "SOUND", 5, nullptr);
    lh_ui_checkbox_bind_changed(&checkbox, checkbox_changed, &state);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_checkbox_get_object_mut(&checkbox)));
    lh_ui_scene_init(&scene, &root);

    lh_ui_input_set_pressed(&input, LH_UI_INPUT_RIGHT);
    lh_ui_scene_update(&scene, &input);
    ASSERT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_checkbox_get_object_mut(&checkbox));
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_ACCEPT);
    lh_ui_scene_update(&scene, &input);
    EXPECT_TRUE(lh_ui_checkbox_is_checked(&checkbox));
    EXPECT_EQ(state.count, 1);
    EXPECT_TRUE(state.checked);

    lh_ui_input_set_pressed(&input, 0);
    lh_ui_scene_update(&scene, &input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_ACCEPT);
    lh_ui_scene_update(&scene, &input);
    EXPECT_FALSE(lh_ui_checkbox_is_checked(&checkbox));
    EXPECT_EQ(state.count, 2);
    EXPECT_FALSE(state.checked);
}

TEST(lh_ui_checkbox, pointer_tap_toggles_but_disabled_control_does_not)
{
    lh_math_rect_t root_bounds, checkbox_bounds;
    lh_ui_object_t root;
    lh_ui_checkbox_t checkbox;
    lh_ui_scene_t scene;
    change_state state{};

    lh_math_rect_init(&root_bounds, 0, 0, 80, 32);
    lh_math_rect_init(&checkbox_bounds, 8, 8, 64, 16);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_checkbox_init(&checkbox, &checkbox_bounds, "SOUND", 5, nullptr);
    lh_ui_checkbox_bind_changed(&checkbox, checkbox_changed, &state);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_checkbox_get_object_mut(&checkbox)));
    lh_ui_scene_init(&scene, &root);

    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_DOWN, 12, 12));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_UP, 12, 12));
    EXPECT_TRUE(lh_ui_checkbox_is_checked(&checkbox));
    EXPECT_EQ(state.count, 1);

    lh_ui_checkbox_change_checked(&checkbox, lh_bool_false);
    ASSERT_EQ(state.count, 2);
    lh_ui_object_set_enabled(lh_ui_checkbox_get_object_mut(&checkbox), lh_bool_false);
    EXPECT_FALSE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_DOWN, 12, 12));
    EXPECT_FALSE(lh_ui_checkbox_is_checked(&checkbox));
    EXPECT_EQ(state.count, 2);
}

TEST(lh_ui_checkbox, paints_ascii_state_marker_and_aligned_label)
{
    const lh_ui_painter_ops_t ops{nullptr, checkbox_fill, checkbox_text, checkbox_measure, nullptr};
    lh_ui_painter_t painter;
    lh_ui_style_t style;
    lh_ui_checkbox_t checkbox;
    lh_math_rect_t bounds;
    paint_trace trace;

    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFu, 0);
    lh_ui_style_set_text(&style, 0, LH_UI_TEXT_ALIGN_CENTER);
    lh_math_rect_init(&bounds, 0, 0, 128, 16);
    lh_ui_checkbox_init(&checkbox, &bounds, "WARM", 4, &style);
    lh_ui_painter_init(&painter, &ops, &trace);

    lh_ui_checkbox_paint(lh_ui_checkbox_get_object_mut(&checkbox), &painter, &bounds,
                         lh_bool_false);
    ASSERT_EQ(trace.texts.size(), 2u);
    EXPECT_EQ(trace.texts[0], "[ ] ");
    EXPECT_EQ(trace.texts[1], "WARM");
    EXPECT_EQ(lh_math_rect_get_x(&trace.bounds[0]), 32);
    EXPECT_EQ(lh_math_rect_get_x(&trace.bounds[1]), 64);
    EXPECT_EQ(trace.fills, 0);

    trace.texts.clear();
    trace.bounds.clear();
    lh_ui_checkbox_change_checked(&checkbox, lh_bool_true);
    lh_ui_checkbox_paint(lh_ui_checkbox_get_object_mut(&checkbox), &painter, &bounds,
                         lh_bool_false);
    ASSERT_EQ(trace.texts.size(), 2u);
    EXPECT_EQ(trace.texts[0], "[X] ");
}

/* The box comes from the style, as for every object: the border the style sets is
   laid along the edges, the background inside it. */
TEST(lh_ui_checkbox, paints_the_border_its_style_sets)
{
    std::vector<lh_u32_t> pixels(10U * 8U, 0xFF000000U);
    lh_ui_painter_soft_t soft{};
    lh_ui_painter_t painter{};
    lh_ui_style_t style;
    lh_math_rect_t bounds;
    lh_ui_checkbox_t widget;

    lh_ui_painter_soft_init(&soft, pixels.data(), 10U, 8U, 10U);
    lh_ui_painter_soft_bind(&soft, &painter);
    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFU, 0x102030FFU);
    lh_ui_style_set_border(&style, 1U, 0xA0B0C0FFU);
    lh_math_rect_init(&bounds, 0, 0, 10U, 8U);
    lh_ui_checkbox_init(&widget, &bounds, "", 0U, &style);
    lh_ui_checkbox_paint(lh_ui_checkbox_get_object_mut(&widget), &painter, &bounds, lh_bool_false);
    EXPECT_EQ(pixels[0], 0xFFA0B0C0U);
    EXPECT_EQ(pixels[7U * 10U + 9U], 0xFFA0B0C0U);
    EXPECT_EQ(pixels[1U * 10U + 1U], 0xFF102030U);
}
