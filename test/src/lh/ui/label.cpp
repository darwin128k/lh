#include <lh/ui/label.h>
#include <lh/ui/painter/soft.h>
#include <lh/ui/scene.h>

#include <gtest/gtest.h>

#include <vector>

struct label_paint_state
{
    lh_math_rect_t clip;
    lh_math_rect_t fill;
    lh_math_rect_t text_bounds;
    const char *text;
    lh_u16_t length;
    lh_u16_t font;
    lh_u32_t fill_color;
    lh_u32_t text_color;
    lh_u8_t fills;
    lh_u8_t draws;
    lh_u8_t align;
};

static void
set_clip(void *context, const lh_math_rect_t *clip)
{
    auto *state = static_cast<label_paint_state *>(context);
    lh_math_rect_init(&state->clip, lh_math_rect_get_x(clip), lh_math_rect_get_y(clip),
                   lh_math_rect_get_width(clip), lh_math_rect_get_height(clip));
}

static void
fill_rect(void *context, const lh_math_rect_t *bounds, lh_u32_t rgba)
{
    auto *state = static_cast<label_paint_state *>(context);
    lh_math_rect_init(&state->fill, lh_math_rect_get_x(bounds), lh_math_rect_get_y(bounds),
                   lh_math_rect_get_width(bounds), lh_math_rect_get_height(bounds));
    state->fill_color = rgba;
    ++state->fills;
}

static void
draw_text(void *context, const lh_math_rect_t *bounds, const char *text, lh_u16_t length,
          lh_u16_t font, lh_u32_t rgba, lh_u8_t align)
{
    auto *state = static_cast<label_paint_state *>(context);
    lh_math_rect_init(&state->text_bounds, lh_math_rect_get_x(bounds), lh_math_rect_get_y(bounds),
                   lh_math_rect_get_width(bounds), lh_math_rect_get_height(bounds));
    state->text = text;
    state->length = length;
    state->font = font;
    state->text_color = rgba;
    state->align = align;
    ++state->draws;
}

static void
draw_image(void *, const lh_math_rect_t *, lh_u16_t)
{
}

static lh_bool_t
measure_text(void *, const char *, lh_u16_t length, lh_u16_t font, lh_u16_t *width,
             lh_u16_t *height)
{
    if (font != 6)
    {
        return lh_bool_false;
    }
    *width = (lh_u16_t)(length * 5u);
    *height = 8;
    return lh_bool_true;
}

static lh_bool_t
get_font_metrics(void *, lh_u16_t font, lh_u16_t *ascent, lh_u16_t *descent, lh_u16_t *line_gap)
{
    if (font != 6 || ascent == nullptr || descent == nullptr || line_gap == nullptr)
    {
        return lh_bool_false;
    }
    *ascent = 6;
    *descent = 2;
    *line_gap = 1;
    return lh_bool_true;
}

TEST(lh_ui_label, paints_text_with_shared_focused_style_and_inset_bounds)
{
    const lh_ui_painter_ops_t ops = {set_clip, fill_rect, draw_text, measure_text, draw_image};
    lh_ui_painter_t painter;
    lh_ui_scene_t scene;
    lh_ui_style_t style;
    lh_ui_label_t label;
    lh_math_rect_t bounds, viewport;
    label_paint_state state{};
    const char text[] = "PLAY";

    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_FOCUSED, 0x112233FFu, 0x445566FFu);
    lh_ui_style_set_text(&style, 6, LH_UI_TEXT_ALIGN_CENTER);
    lh_ui_style_set_padding(&style, 1, 2, 3, 4);
    lh_math_rect_init(&bounds, 10, 10, 30, 20);
    lh_math_rect_init(&viewport, 0, 0, 64, 48);
    lh_ui_label_init(&label, &bounds, text, 4, &style);
    lh_ui_object_set_focusable(lh_ui_label_get_object_mut(&label), lh_bool_true);
    lh_ui_scene_init(&scene, lh_ui_label_get_object_mut(&label));
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, lh_ui_label_get_object_mut(&label)));
    lh_ui_painter_init(&painter, &ops, &state);

    lh_ui_scene_paint(&scene, &painter, &viewport);

    ASSERT_EQ(state.draws, 1);
    EXPECT_EQ(state.text, text);
    EXPECT_EQ(state.length, 4);
    EXPECT_EQ(state.font, 6);
    EXPECT_EQ(state.text_color, 0x112233FFu);
    EXPECT_EQ(state.align, LH_UI_TEXT_ALIGN_CENTER);
    EXPECT_EQ(lh_math_rect_get_x(&state.text_bounds), 14);
    EXPECT_EQ(lh_math_rect_get_y(&state.text_bounds), 11);
    EXPECT_EQ(lh_math_rect_get_width(&state.text_bounds), 24);
    EXPECT_EQ(lh_math_rect_get_height(&state.text_bounds), 16);
    EXPECT_EQ(state.fills, 1);
    EXPECT_EQ(state.fill_color, 0x445566FFu);
}

TEST(lh_ui_label, measures_intrinsic_text_and_includes_effective_padding)
{
    const lh_ui_painter_ops_t ops = {set_clip,     fill_rect,        draw_text,
                                     measure_text, draw_image,       nullptr,
                                     nullptr,      get_font_metrics, nullptr};
    lh_ui_painter_t painter;
    lh_ui_style_t style;
    lh_ui_label_t label;
    lh_math_rect_t bounds;
    label_paint_state state{};
    const char text[] = "PLAY";
    lh_math_rect_init(&bounds, 10, 10, 30, 20);
    lh_ui_style_init(&style);
    lh_ui_style_set_text(&style, 6, LH_UI_TEXT_ALIGN_LEFT);
    lh_ui_style_set_padding(&style, 1, 2, 3, 4);
    lh_ui_label_init(&label, &bounds, text, 4, &style);
    lh_ui_painter_init(&painter, &ops, &state);

    ASSERT_TRUE(lh_ui_label_measure(&label, &painter));
    EXPECT_EQ(lh_ui_object_get_preferred_width(lh_ui_label_get_object_mut(&label)), 26);
    EXPECT_EQ(lh_ui_object_get_preferred_height(lh_ui_label_get_object_mut(&label)), 12);
    EXPECT_EQ(lh_ui_object_get_baseline(lh_ui_label_get_object_mut(&label)), 7);

    /* A visible border adds to every side, as in CSS, and moves the baseline down. */
    lh_ui_style_set_border(&style, 2, 0xFFFFFFFFU);
    ASSERT_TRUE(lh_ui_label_measure(&label, &painter));
    EXPECT_EQ(lh_ui_object_get_preferred_width(lh_ui_label_get_object_mut(&label)), 30);
    EXPECT_EQ(lh_ui_object_get_preferred_height(lh_ui_label_get_object_mut(&label)), 16);
    EXPECT_EQ(lh_ui_object_get_baseline(lh_ui_label_get_object_mut(&label)), 9);
}

TEST(lh_ui_label, leaves_preferred_size_when_backend_has_no_measurement)
{
    const lh_ui_painter_ops_t ops = {nullptr, nullptr, nullptr, nullptr, nullptr};
    lh_ui_painter_t painter;
    lh_ui_style_t style;
    lh_ui_label_t label;
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 30, 12);
    lh_ui_style_init(&style);
    lh_ui_label_init(&label, &bounds, "PLAY", 4, &style);
    lh_ui_painter_init(&painter, &ops, nullptr);

    EXPECT_FALSE(lh_ui_label_measure(&label, &painter));
    EXPECT_EQ(lh_ui_object_get_preferred_width(lh_ui_label_get_object_mut(&label)), 30);
    EXPECT_EQ(lh_ui_object_get_preferred_height(lh_ui_label_get_object_mut(&label)), 12);
}

TEST(lh_ui_label, text_changes_invalidate_the_label_bounds)
{
    lh_ui_scene_t scene;
    lh_ui_label_t label;
    lh_ui_style_t style;
    lh_math_rect_t bounds, viewport, storage[2];
    lh_ui_damage_t damage;
    const char first[] = "OLD";
    const char second[] = "NEW";

    lh_math_rect_init(&bounds, 5, 7, 24, 8);
    lh_math_rect_init(&viewport, 0, 0, 64, 48);
    lh_ui_style_init(&style);
    lh_ui_label_init(&label, &bounds, first, 3, &style);
    lh_ui_scene_init(&scene, lh_ui_label_get_object_mut(&label));
    lh_ui_damage_init(&damage, storage, 2, &viewport);
    lh_ui_scene_set_damage(&scene, &damage);
    lh_ui_damage_clear(&damage);

    lh_ui_label_change_text(&label, second, 3);

    ASSERT_EQ(lh_ui_damage_get_size(&damage), 1);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_damage_get_rectangle(&damage, 0)), 5);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_damage_get_rectangle(&damage, 0)), 7);
}

/* The box comes from the style, as for every object: the border the style sets is
   laid along the edges, the background inside it. */
TEST(lh_ui_label, paints_the_border_its_style_sets)
{
    std::vector<lh_u32_t> pixels(10U * 8U, 0xFF000000U);
    lh_ui_painter_soft_t soft{};
    lh_ui_painter_t painter{};
    lh_ui_style_t style;
    lh_math_rect_t bounds;
    lh_ui_label_t widget;

    lh_ui_painter_soft_init(&soft, pixels.data(), 10U, 8U, 10U);
    lh_ui_painter_soft_bind(&soft, &painter);
    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFU, 0x102030FFU);
    lh_ui_style_set_border(&style, 1U, 0xA0B0C0FFU);
    lh_math_rect_init(&bounds, 0, 0, 10U, 8U);
    lh_ui_label_init(&widget, &bounds, "", 0U, &style);
    lh_ui_label_paint(lh_ui_label_get_object_mut(&widget), &painter, &bounds, lh_bool_false);
    EXPECT_EQ(pixels[0], 0xFFA0B0C0U);
    EXPECT_EQ(pixels[7U * 10U + 9U], 0xFFA0B0C0U);
    EXPECT_EQ(pixels[1U * 10U + 1U], 0xFF102030U);
}
