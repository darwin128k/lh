extern "C"
{
#include <lh/ui/painter.h>
#include <lh/ui/color.h>
#include <lh/ui/button.h>
#include <lh/ui/style.h>
}

#include <gtest/gtest.h>

struct painter_state
{
    lh_ui_rect_t clip;
    lh_ui_rect_t filled;
    lh_ui_rect_t first_filled;
    lh_ui_rect_t fill_bounds[8];
    lh_u32_t fill_colors[8];
    lh_u32_t first_fill_rgba;
    lh_u32_t fill_rgba;
    lh_u32_t text_rgba;
    lh_u16_t text_length;
    lh_u16_t font;
    lh_u16_t image;
    lh_u8_t align;
    lh_u8_t fills;
    lh_u8_t texts;
    lh_u8_t images;
};

static void
set_clip(void *context, const lh_ui_rect_t *clip)
{
    auto *state = static_cast<painter_state *>(context);
    lh_ui_rect_set(&state->clip, lh_ui_rect_get_x(clip), lh_ui_rect_get_y(clip),
                   lh_ui_rect_get_width(clip), lh_ui_rect_get_height(clip));
}

static void
fill_rect(void *context, const lh_ui_rect_t *bounds, lh_u32_t rgba)
{
    auto *state = static_cast<painter_state *>(context);
    if (state->fills < 8)
    {
        lh_ui_rect_set(&state->fill_bounds[state->fills], lh_ui_rect_get_x(bounds),
                       lh_ui_rect_get_y(bounds), lh_ui_rect_get_width(bounds),
                       lh_ui_rect_get_height(bounds));
        state->fill_colors[state->fills] = rgba;
    }
    if (state->fills == 0)
    {
        lh_ui_rect_set(&state->first_filled, lh_ui_rect_get_x(bounds), lh_ui_rect_get_y(bounds),
                       lh_ui_rect_get_width(bounds), lh_ui_rect_get_height(bounds));
        state->first_fill_rgba = rgba;
    }
    lh_ui_rect_set(&state->filled, lh_ui_rect_get_x(bounds), lh_ui_rect_get_y(bounds),
                   lh_ui_rect_get_width(bounds), lh_ui_rect_get_height(bounds));
    state->fill_rgba = rgba;
    ++state->fills;
}

static void
draw_text(void *context, const lh_ui_rect_t *, const char *, lh_u16_t length, lh_u16_t font, lh_u32_t rgba,
          lh_u8_t align)
{
    auto *state = static_cast<painter_state *>(context);
    state->text_length = length;
    state->font = font;
    state->text_rgba = rgba;
    state->align = align;
    ++state->texts;
}

static void
draw_image(void *context, const lh_ui_rect_t *, lh_u16_t image)
{
    auto *state = static_cast<painter_state *>(context);
    state->image = image;
    ++state->images;
}

static void
set_opacity(void *, lh_u8_t)
{
}

static lh_bool_t
get_image_size(void *, lh_u16_t image, lh_u16_t *width, lh_u16_t *height)
{
    if (image != 7 || width == nullptr || height == nullptr) return lh_bool_false;
    *width = 12;
    *height = 9;
    return lh_bool_true;
}

static lh_bool_t
measure_text(void *, const char *, lh_u16_t length, lh_u16_t font,
             lh_u16_t *width, lh_u16_t *height)
{
    if (font != 3)
    {
        *width = 0;
        *height = 0;
        return lh_bool_false;
    }
    *width = (lh_u16_t)(length * 6u);
    *height = 7;
    return lh_bool_true;
}

static lh_bool_t
get_font_metrics(void *, lh_u16_t font, lh_u16_t *ascent, lh_u16_t *descent,
                 lh_u16_t *line_gap)
{
    if ((font != 9 && font != 10) || ascent == nullptr || descent == nullptr ||
        line_gap == nullptr)
        return lh_bool_false;
    *ascent = font == 10 ? 65535 : 8;
    *descent = 2;
    *line_gap = 1;
    return lh_bool_true;
}

static lh_bool_t
get_glyph_metrics(void *, lh_u16_t font, lh_u32_t codepoint, lh_u16_t *advance,
                  lh_s16_t *bearing_x, lh_s16_t *bearing_y, lh_u16_t *width,
                  lh_u16_t *height)
{
    if (font != 9 || advance == nullptr || bearing_x == nullptr || bearing_y == nullptr ||
        width == nullptr || height == nullptr)
        return lh_bool_false;
    *bearing_x = 0;
    *bearing_y = 8;
    *height = 8;
    if (codepoint == 'i')
    {
        *advance = 4;
        *width = 2;
    }
    else if (codepoint == 'W')
    {
        *advance = 9;
        *width = 8;
    }
    else
    {
        *advance = 5;
        *width = 3;
    }
    return lh_bool_true;
}

TEST(lh_ui_painter, exposes_font_metrics_and_measures_from_glyphs_when_text_measurement_is_absent)
{
    const lh_ui_painter_ops_t ops = {
        nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
        get_font_metrics, get_glyph_metrics};
    lh_ui_painter_t painter;
    lh_ui_painter_init(&painter, &ops, nullptr);
    lh_u16_t ascent = 0, descent = 0, gap = 0, width = 0, height = 0, advance = 0;
    lh_s16_t bearing_x = 0, bearing_y = 0;

    EXPECT_TRUE(lh_ui_painter_try_get_font_metrics(&painter, 9, &ascent, &descent, &gap));
    EXPECT_EQ(ascent, 8);
    EXPECT_EQ(descent, 2);
    EXPECT_EQ(gap, 1);
    EXPECT_TRUE(lh_ui_painter_try_get_glyph_metrics(&painter, 9, 'W', &advance, &bearing_x,
                                                    &bearing_y, &width, &height));
    EXPECT_EQ(advance, 9);
    EXPECT_EQ(bearing_x, 0);
    EXPECT_EQ(bearing_y, 8);
    EXPECT_EQ(width, 8);
    EXPECT_EQ(height, 8);
    EXPECT_TRUE(lh_ui_painter_try_measure_text_from_glyphs(&painter, "iW\nW", 4, 9,
                                                          &width, &height));
    EXPECT_EQ(width, 13);
    EXPECT_EQ(height, 22);

    width = 77;
    height = 88;
    const char malformed[] = {static_cast<char>(0xC0), static_cast<char>(0x80)};
    EXPECT_FALSE(lh_ui_painter_try_measure_text_from_glyphs(&painter, malformed, 2, 9,
                                                           &width, &height));
    EXPECT_EQ(width, 77);
    EXPECT_EQ(height, 88);
    EXPECT_FALSE(lh_ui_painter_try_get_glyph_metrics(&painter, 9, 0xD800u, &advance,
                                                     &bearing_x, &bearing_y, &width, &height));
    EXPECT_FALSE(lh_ui_painter_try_measure_text_from_glyphs(&painter, "\n", 1, 10,
                                                           &width, &height));
    EXPECT_EQ(width, 77);
    EXPECT_EQ(height, 88);
}

TEST(lh_ui_painter, forwards_primitives_and_clip_to_backend)
{
    const lh_ui_painter_ops_t ops = {
        set_clip, fill_rect, draw_text, measure_text, draw_image};
    painter_state state{};
    lh_ui_painter_t painter;
    lh_ui_rect_t clip, bounds;
    const char text[] = "OK";
    lh_ui_painter_init(&painter, &ops, &state);
    EXPECT_EQ(lh_ui_painter_get_ops(&painter), &ops);
    EXPECT_EQ(lh_ui_painter_get_context(&painter), &state);
    lh_ui_rect_set(&clip, 4, 5, 20, 12);
    lh_ui_rect_set(&bounds, 7, 8, 3, 2);

    lh_ui_painter_set_clip(&painter, &clip);
    lh_ui_painter_fill_rect(&painter, &bounds, 0x336699FFu);
    lh_ui_painter_draw_text(&painter, &bounds, text, 2, 3, 0x112233FFu, LH_UI_TEXT_ALIGN_CENTER);
    lh_ui_painter_draw_image(&painter, &bounds, 7);

    EXPECT_EQ(lh_ui_rect_get_x(&state.clip), 4);
    EXPECT_EQ(lh_ui_rect_get_y(&state.clip), 5);
    EXPECT_EQ(lh_ui_rect_get_x(&state.filled), 7);
    EXPECT_EQ(state.fill_rgba, 0x336699FFu);
    EXPECT_EQ(state.fills, 1);
    EXPECT_EQ(state.text_length, 2);
    EXPECT_EQ(state.font, 3);
    EXPECT_EQ(state.text_rgba, 0x112233FFu);
    EXPECT_EQ(state.align, LH_UI_TEXT_ALIGN_CENTER);
    EXPECT_EQ(state.image, 7);
    EXPECT_EQ(state.texts, 1);
    EXPECT_EQ(state.images, 1);

    lh_u16_t text_width = 0, text_height = 0;
    EXPECT_TRUE(lh_ui_painter_try_measure_text(&painter, text, 2, 3,
                                               &text_width, &text_height));
    EXPECT_EQ(text_width, 12);
    EXPECT_EQ(text_height, 7);
}

TEST(lh_ui_painter, draws_a_clipped_coordinate_safe_flat_shadow)
{
    const lh_ui_painter_ops_t ops = {
        set_clip, fill_rect, draw_text, measure_text, draw_image};
    painter_state state{};
    lh_ui_painter_t painter;
    lh_ui_rect_t bounds;
    lh_ui_rect_set(&bounds, 10, 20, 5, 6);
    lh_ui_painter_init(&painter, &ops, &state);

    lh_ui_painter_draw_shadow(&painter, &bounds, -3, 4, 0x10203080u);
    EXPECT_EQ(state.fills, 1);
    EXPECT_EQ(lh_ui_rect_get_x(&state.filled), 7);
    EXPECT_EQ(lh_ui_rect_get_y(&state.filled), 24);
    EXPECT_EQ(lh_ui_rect_get_width(&state.filled), 5);
    EXPECT_EQ(lh_ui_rect_get_height(&state.filled), 6);
    EXPECT_EQ(state.fill_rgba, 0x10203080u);

    lh_ui_painter_draw_shadow(&painter, &bounds, 1, 1, 0x00000000u);
    EXPECT_EQ(state.fills, 1);
}

TEST(lh_ui_button, hover_style_is_used_for_painting)
{
    lh_ui_rect_t bounds;
    lh_ui_button_t button;
    lh_ui_style_t style;
    lh_ui_painter_t painter;
    const lh_ui_painter_ops_t ops = {
        set_clip, fill_rect, draw_text, measure_text, draw_image};
    painter_state state{};

    lh_ui_rect_set(&bounds, 0, 0, 40, 16);
    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFu, 0x111111FFu);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_HOVERED, 0xFFFFFFFFu, 0x2255AAFFu);
    lh_ui_button_init(&button, &bounds, "OK", 2, &style);
    lh_ui_object_set_hovered(lh_ui_button_get_object(&button), lh_bool_true);
    lh_ui_painter_init(&painter, &ops, &state);

    lh_ui_button_paint(lh_ui_button_get_object(&button), &painter, &bounds, lh_bool_false);

    EXPECT_EQ(state.fill_rgba, 0x2255AAFFu);
}

TEST(lh_ui_button, paints_a_border_around_an_inset_opaque_face)
{
    lh_ui_rect_t bounds;
    lh_ui_button_t button;
    lh_ui_style_t style;
    lh_ui_painter_t painter;
    const lh_ui_painter_ops_t ops = {
        set_clip, fill_rect, draw_text, measure_text, draw_image};
    painter_state state{};
    lh_ui_rect_set(&bounds, 10, 12, 40, 16);
    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFu, 0x112233FFu);
    lh_ui_style_set_border(&style, 2, 0xAABBCCFFu);
    lh_ui_button_init(&button, &bounds, "X", 1, &style);
    lh_ui_painter_init(&painter, &ops, &state);

    lh_ui_button_paint(lh_ui_button_get_object(&button), &painter, &bounds, lh_bool_false);

    EXPECT_EQ(state.fills, 5);
    EXPECT_EQ(state.first_fill_rgba, 0xAABBCCFFu);
    EXPECT_EQ(lh_ui_rect_get_x(&state.first_filled), 10);
    EXPECT_EQ(lh_ui_rect_get_y(&state.first_filled), 12);
    EXPECT_EQ(lh_ui_rect_get_width(&state.first_filled), 40);
    EXPECT_EQ(lh_ui_rect_get_height(&state.first_filled), 2);
    EXPECT_EQ(state.fill_rgba, 0x112233FFu);
    EXPECT_EQ(lh_ui_rect_get_x(&state.filled), 12);
    EXPECT_EQ(lh_ui_rect_get_y(&state.filled), 14);
    EXPECT_EQ(lh_ui_rect_get_width(&state.filled), 36);
    EXPECT_EQ(lh_ui_rect_get_height(&state.filled), 12);
}

TEST(lh_ui_button, paints_border_strips_when_the_background_is_transparent)
{
    lh_ui_rect_t bounds;
    lh_ui_button_t button;
    lh_ui_style_t style;
    lh_ui_painter_t painter;
    const lh_ui_painter_ops_t ops = {
        set_clip, fill_rect, draw_text, measure_text, draw_image};
    painter_state state{};
    lh_ui_rect_set(&bounds, 10, 12, 40, 16);
    lh_ui_style_init(&style);
    lh_ui_style_set_border(&style, 2, 0xAABBCCFFu);
    lh_ui_button_init(&button, &bounds, "X", 1, &style);
    lh_ui_painter_init(&painter, &ops, &state);

    lh_ui_button_paint(lh_ui_button_get_object(&button), &painter, &bounds, lh_bool_false);

    EXPECT_EQ(state.fills, 4);
    EXPECT_EQ(state.first_fill_rgba, 0xAABBCCFFu);
    EXPECT_EQ(lh_ui_rect_get_width(&state.first_filled), 40);
    EXPECT_EQ(lh_ui_rect_get_height(&state.first_filled), 2);
    EXPECT_EQ(state.fill_rgba, 0xAABBCCFFu);
    EXPECT_EQ(lh_ui_rect_get_x(&state.filled), 48);
    EXPECT_EQ(lh_ui_rect_get_y(&state.filled), 14);
    EXPECT_EQ(lh_ui_rect_get_width(&state.filled), 2);
    EXPECT_EQ(lh_ui_rect_get_height(&state.filled), 12);
}

TEST(lh_ui_painter, coalesces_adjacent_gradient_bands_with_the_same_color)
{
    const lh_ui_painter_ops_t ops = {nullptr, fill_rect, nullptr, nullptr, nullptr};
    const lh_u32_t palette[] = {0x112233FFu, 0x112233FFu, 0x445566FFu,
                                0x445566FFu, 0x112233FFu};
    lh_ui_painter_t painter;
    lh_ui_rect_t bounds;
    painter_state state{};
    lh_ui_rect_set(&bounds, 3, 5, 20, 10);
    lh_ui_painter_init(&painter, &ops, &state);

    lh_ui_painter_fill_gradient(&painter, &bounds, palette, 5);

    ASSERT_EQ(state.fills, 3);
    EXPECT_EQ(lh_ui_rect_get_x(&state.first_filled), 3);
    EXPECT_EQ(lh_ui_rect_get_y(&state.first_filled), 5);
    EXPECT_EQ(lh_ui_rect_get_height(&state.first_filled), 4);
    EXPECT_EQ(state.first_fill_rgba, 0x112233FFu);
    EXPECT_EQ(lh_ui_rect_get_y(&state.fill_bounds[1]), 9);
    EXPECT_EQ(lh_ui_rect_get_height(&state.fill_bounds[1]), 4);
    EXPECT_EQ(state.fill_colors[1], 0x445566FFu);
    EXPECT_EQ(lh_ui_rect_get_y(&state.filled), 13);
    EXPECT_EQ(lh_ui_rect_get_height(&state.filled), 2);
    EXPECT_EQ(state.fill_rgba, 0x112233FFu);
}

TEST(lh_ui_painter, treats_missing_backend_slots_as_unsupported_operations)
{
    const lh_ui_painter_ops_t ops = {nullptr, nullptr, nullptr, nullptr, nullptr};
    lh_ui_painter_t painter;
    lh_ui_rect_t bounds;
    lh_ui_rect_set(&bounds, 0, 0, 8, 8);
    lh_ui_painter_init(&painter, &ops, nullptr);

    EXPECT_NO_THROW(lh_ui_painter_set_clip(&painter, &bounds));
    EXPECT_NO_THROW(lh_ui_painter_fill_rect(&painter, &bounds, 0xFFFFFFFFu));
    EXPECT_NO_THROW(lh_ui_painter_draw_text(&painter, &bounds, "x", 1, 0,
                                            0xFFFFFFFFu, LH_UI_TEXT_ALIGN_LEFT));
    EXPECT_NO_THROW(lh_ui_painter_draw_image(&painter, &bounds, 1));
    lh_u16_t width = 99, height = 99;
    EXPECT_FALSE(lh_ui_painter_try_measure_text(&painter, "x", 1, 0, &width, &height));
    EXPECT_EQ(width, 99);
    EXPECT_EQ(height, 99);
    EXPECT_EQ(lh_ui_painter_get_capabilities(&painter), 0);
}

TEST(lh_ui_painter, reports_connected_backend_operations)
{
    lh_ui_painter_ops_t ops = {
        set_clip, fill_rect, draw_text, measure_text, draw_image, set_opacity,
        get_image_size, get_font_metrics, get_glyph_metrics};
    lh_ui_painter_t painter;
    painter_state state{};
    lh_ui_painter_init(&painter, &ops, &state);

    lh_u16_t expected = LH_UI_PAINTER_CAPABILITY_CLIP |
                        LH_UI_PAINTER_CAPABILITY_FILL_RECT |
                        LH_UI_PAINTER_CAPABILITY_TEXT |
                        LH_UI_PAINTER_CAPABILITY_TEXT_MEASURE |
                        LH_UI_PAINTER_CAPABILITY_IMAGE |
                        LH_UI_PAINTER_CAPABILITY_OPACITY |
                        LH_UI_PAINTER_CAPABILITY_IMAGE_SIZE |
                        LH_UI_PAINTER_CAPABILITY_FONT_METRICS |
                        LH_UI_PAINTER_CAPABILITY_GLYPH_METRICS;
    EXPECT_EQ(lh_ui_painter_get_capabilities(&painter), expected);

    lh_u16_t image_width = 0, image_height = 0;
    EXPECT_TRUE(lh_ui_painter_try_get_image_size(&painter, 7,
                                                 &image_width, &image_height));
    EXPECT_EQ(image_width, 12);
    EXPECT_EQ(image_height, 9);
    image_width = 44;
    image_height = 55;
    EXPECT_FALSE(lh_ui_painter_try_get_image_size(&painter, 8,
                                                  &image_width, &image_height));
    EXPECT_EQ(image_width, 44);
    EXPECT_EQ(image_height, 55);

    lh_ui_painter_ops_set_set_opacity(&ops, nullptr);
    lh_ui_painter_ops_set_draw_text(&ops, nullptr);
    lh_ui_painter_ops_set_image_size(&ops, nullptr);
    lh_ui_painter_ops_set_font_metrics(&ops, nullptr);
    lh_ui_painter_ops_set_glyph_metrics(&ops, nullptr);
    EXPECT_EQ(lh_ui_painter_get_capabilities(&painter),
              expected & (lh_u16_t)~(LH_UI_PAINTER_CAPABILITY_TEXT |
                                     LH_UI_PAINTER_CAPABILITY_OPACITY |
                                     LH_UI_PAINTER_CAPABILITY_IMAGE_SIZE |
                                     LH_UI_PAINTER_CAPABILITY_FONT_METRICS |
                                     LH_UI_PAINTER_CAPABILITY_GLYPH_METRICS));
}

TEST(lh_ui_color, makes_a_ramp_across_all_rgba_channels)
{
    const lh_u32_t first = 0x00FF2080u;
    const lh_u32_t last = 0xFF008000u;
    lh_u32_t palette[3]{};

    lh_ui_color_make_ramp(nullptr, 0, first, last);
    lh_ui_color_make_ramp(palette, 1, first, last);
    EXPECT_EQ(palette[0], first);
    EXPECT_EQ(palette[1], 0u);

    lh_ui_color_make_ramp(palette, 3, first, last);
    EXPECT_EQ(palette[0], first);
    EXPECT_EQ(palette[1], 0x807F5040u);
    EXPECT_EQ(palette[2], last);
}
