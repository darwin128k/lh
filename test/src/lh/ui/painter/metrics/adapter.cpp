#include <lh/ui/painter/metrics/adapter.h>
#include <lh/ui/label.h>
#include <lh/ui/text/block.h>
#include <lh/ui/text/field.h>

#include <gtest/gtest.h>
#include <string>

namespace
{
struct metrics_painter_state
{
    lh_u8_t draw_count = 0;
    const char *drawn_lines[2]{};
    lh_u16_t drawn_lengths[2]{};
    lh_s16_t drawn_x[2]{};
    lh_u32_t fill_color = 0;
};

void
set_clip(void *, const lh_math_rect_t *)
{
}

void
fill_rect(void *context, const lh_math_rect_t *, lh_u32_t rgba)
{
    static_cast<metrics_painter_state *>(context)->fill_color = rgba;
}

void
draw_text(void *context, const lh_math_rect_t *bounds, const char *text, lh_u16_t length, lh_u16_t,
          lh_u32_t, lh_u8_t)
{
    auto *state = static_cast<metrics_painter_state *>(context);
    if (state->draw_count < 2)
    {
        state->drawn_lines[state->draw_count] = text;
        state->drawn_lengths[state->draw_count] = length;
        state->drawn_x[state->draw_count] = lh_math_rect_get_x(bounds);
    }
    ++state->draw_count;
}

lh_bool_t
get_font_metrics(void *, lh_u16_t font, lh_u16_t *ascent, lh_u16_t *descent, lh_u16_t *line_gap)
{
    if (font != 6)
    {
        return lh_bool_false;
    }
    *ascent = 6;
    *descent = 2;
    *line_gap = 0;
    return lh_bool_true;
}

lh_bool_t
get_glyph_metrics(void *, lh_u16_t font, lh_u32_t codepoint, lh_u16_t *advance, lh_s16_t *bearing_x,
                  lh_s16_t *bearing_y, lh_u16_t *width, lh_u16_t *height)
{
    if (font != 6 || codepoint < 0x20u || codepoint > 0x7Eu)
    {
        return lh_bool_false;
    }
    *advance = 5;
    *bearing_x = 0;
    *bearing_y = 6;
    *width = 5;
    *height = 8;
    return lh_bool_true;
}

lh_bool_t
measure_text(void *, const char *, lh_u16_t length, lh_u16_t, lh_u16_t *width, lh_u16_t *height)
{
    *width = (lh_u16_t)(length * 3u);
    *height = 4;
    return lh_bool_true;
}
} // namespace

TEST(lh_ui_painter_metrics_adapter, adds_glyph_measurement_and_keeps_source_capabilities)
{
    const lh_ui_painter_ops_t source_ops = {set_clip, fill_rect,        draw_text,
                                            nullptr,  nullptr,          nullptr,
                                            nullptr,  get_font_metrics, get_glyph_metrics};
    metrics_painter_state state{};
    lh_ui_painter_t source;
    lh_ui_painter_metrics_adapter_t adapter;
    lh_ui_style_t style;
    lh_ui_text_block_t block;
    lh_math_rect_t bounds;

    lh_ui_painter_init(&source, &source_ops, &state);
    lh_ui_painter_metrics_adapter_init(&adapter, &source);
    lh_ui_painter_t *painter = lh_ui_painter_metrics_adapter_get_painter_mut(&adapter);
    const lh_u16_t capabilities = lh_ui_painter_get_capabilities(painter);
    EXPECT_EQ(lh_ui_painter_metrics_adapter_get_source(&adapter), &source);
    EXPECT_EQ(lh_ui_painter_metrics_adapter_get_ops(&adapter), lh_ui_painter_get_ops(painter));
    EXPECT_NE(capabilities & LH_UI_PAINTER_CAPABILITY_FILL_RECT, 0);
    EXPECT_NE(capabilities & LH_UI_PAINTER_CAPABILITY_TEXT, 0);
    EXPECT_NE(capabilities & LH_UI_PAINTER_CAPABILITY_TEXT_MEASURE, 0);
    EXPECT_NE(capabilities & LH_UI_PAINTER_CAPABILITY_FONT_METRICS, 0);
    EXPECT_NE(capabilities & LH_UI_PAINTER_CAPABILITY_GLYPH_METRICS, 0);
    EXPECT_EQ(capabilities & LH_UI_PAINTER_CAPABILITY_IMAGE, 0);

    lh_u16_t width = 0, height = 0;
    ASSERT_TRUE(lh_ui_painter_try_measure_text(painter, "ONE\nTWO", 7, 6, &width, &height));
    EXPECT_EQ(width, 15);
    EXPECT_EQ(height, 16);
    const char malformed[] = {static_cast<char>(0xC0), static_cast<char>(0x80)};
    width = 77;
    height = 88;
    EXPECT_FALSE(lh_ui_painter_try_measure_text(painter, malformed, 2, 6, &width, &height));
    EXPECT_EQ(width, 77);
    EXPECT_EQ(height, 88);

    lh_math_rect_init(&bounds, 0, 0, 20, 32);
    lh_ui_style_init(&style);
    lh_ui_style_set_text(&style, 6, LH_UI_TEXT_ALIGN_LEFT);
    lh_ui_text_block_init(&block, &bounds, "ONE TWO", 7, &style);
    ASSERT_TRUE(lh_ui_text_block_measure(&block, painter));
    EXPECT_EQ(lh_ui_object_get_preferred_height(lh_ui_text_block_get_object_mut(&block)), 16);
    lh_ui_text_block_paint(lh_ui_text_block_get_object_mut(&block), painter, &bounds,
                           lh_bool_false);
    ASSERT_EQ(state.draw_count, 2);
    EXPECT_EQ(std::string(state.drawn_lines[0], state.drawn_lengths[0]), "ONE");
    EXPECT_EQ(std::string(state.drawn_lines[1], state.drawn_lengths[1]), "TWO");

    lh_math_rect_t fill_bounds;
    lh_math_rect_init(&fill_bounds, 0, 0, 1, 1);
    lh_ui_painter_fill_rect(painter, &fill_bounds, 0x123456FFu);
    EXPECT_EQ(state.fill_color, 0x123456FFu);
}

TEST(lh_ui_painter_metrics_adapter, forwards_native_measurement_without_claiming_missing_metrics)
{
    const lh_ui_painter_ops_t source_ops = {nullptr, nullptr, nullptr, measure_text, nullptr,
                                            nullptr, nullptr, nullptr, nullptr};
    const lh_ui_painter_ops_t empty_ops = {nullptr, nullptr, nullptr, nullptr, nullptr,
                                           nullptr, nullptr, nullptr, nullptr};
    lh_ui_painter_t source;
    lh_ui_painter_t empty_source;
    lh_ui_painter_metrics_adapter_t adapter;
    lh_ui_painter_init(&source, &source_ops, nullptr);
    lh_ui_painter_init(&empty_source, &empty_ops, nullptr);
    lh_ui_painter_metrics_adapter_init(&adapter, &source);
    lh_ui_painter_t *painter = lh_ui_painter_metrics_adapter_get_painter_mut(&adapter);

    lh_u16_t width = 0, height = 0;
    ASSERT_TRUE(lh_ui_painter_try_measure_text(painter, "abc", 3, 0, &width, &height));
    EXPECT_EQ(width, 9);
    EXPECT_EQ(height, 4);
    EXPECT_NE(lh_ui_painter_get_capabilities(painter) & LH_UI_PAINTER_CAPABILITY_TEXT_MEASURE, 0);
    EXPECT_EQ(lh_ui_painter_get_capabilities(painter) & LH_UI_PAINTER_CAPABILITY_GLYPH_METRICS, 0);

    lh_ui_painter_metrics_adapter_change_source(&adapter, &empty_source);
    EXPECT_EQ(lh_ui_painter_get_capabilities(painter) & LH_UI_PAINTER_CAPABILITY_TEXT_MEASURE, 0);
}

TEST(lh_ui_painter_metrics_adapter, measures_labels_and_places_text_field_caret_by_advance)
{
    const lh_ui_painter_ops_t source_ops = {set_clip, fill_rect,        draw_text,
                                            nullptr,  nullptr,          nullptr,
                                            nullptr,  get_font_metrics, get_glyph_metrics};
    metrics_painter_state state{};
    lh_ui_painter_t source;
    lh_ui_painter_metrics_adapter_t adapter;
    lh_ui_style_t style;
    lh_ui_label_t label;
    lh_ui_text_field_t field;
    lh_math_rect_t bounds;
    char buffer[8];

    lh_ui_painter_init(&source, &source_ops, &state);
    lh_ui_painter_metrics_adapter_init(&adapter, &source);
    lh_ui_painter_t *painter = lh_ui_painter_metrics_adapter_get_painter_mut(&adapter);
    lh_math_rect_init(&bounds, 10, 20, 40, 12);
    lh_ui_style_init(&style);
    lh_ui_style_set_text(&style, 6, LH_UI_TEXT_ALIGN_LEFT);

    lh_ui_label_init(&label, &bounds, "iW", 2, &style);
    ASSERT_TRUE(lh_ui_label_measure(&label, painter));
    EXPECT_EQ(lh_ui_object_get_preferred_width(lh_ui_label_get_object_mut(&label)), 10);
    EXPECT_EQ(lh_ui_object_get_baseline(lh_ui_label_get_object_mut(&label)), 6);

    ASSERT_TRUE(lh_ui_text_field_try_init(&field, &bounds, buffer, sizeof(buffer), &style));
    ASSERT_TRUE(lh_ui_text_field_try_insert(&field, 'i'));
    ASSERT_TRUE(lh_ui_text_field_try_insert(&field, 'W'));
    ASSERT_TRUE(lh_ui_text_field_try_set_cursor(&field, 1));
    lh_ui_text_field_paint(lh_ui_text_field_get_object_mut(&field), painter, &bounds, lh_bool_true);

    ASSERT_EQ(state.draw_count, 2);
    EXPECT_EQ(std::string(state.drawn_lines[0], state.drawn_lengths[0]), "iW");
    EXPECT_EQ(std::string(state.drawn_lines[1], state.drawn_lengths[1]), "_");
    EXPECT_EQ(state.drawn_x[0], 10);
    EXPECT_EQ(state.drawn_x[1], 15);
}
