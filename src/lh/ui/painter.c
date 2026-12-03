/** @file painter.c @brief Calls into the active UI painter backend. */

#include <lh/ui/painter.h>
#include <lh/core/null.h>
#include <lh/core/util/interval.h>

const lh_ui_painter_ops_t *
lh_ui_painter_get_ops(const lh_ui_painter_t *self)
{
    return self->ops;
}

void *
lh_ui_painter_get_context(const lh_ui_painter_t *self)
{
    return self->context;
}

void
lh_ui_painter_set_ops(lh_ui_painter_t *self, const lh_ui_painter_ops_t *ops)
{
    self->ops = ops;
}

void
lh_ui_painter_set_context(lh_ui_painter_t *self, void *context)
{
    self->context = context;
}

void
lh_ui_painter_init(lh_ui_painter_t *self, const lh_ui_painter_ops_t *ops, void *context)
{
    lh_ui_painter_set_ops(self, ops);
    lh_ui_painter_set_context(self, context);
}

lh_u16_t
lh_ui_painter_get_capabilities(const lh_ui_painter_t *self)
{
    const lh_ui_painter_ops_t *ops = lh_ui_painter_get_ops(self);
    lh_u16_t capabilities = 0;

    if (lh_ui_painter_ops_get_set_clip(ops) != lh_null)
    {
        capabilities |= LH_UI_PAINTER_CAPABILITY_CLIP;
    }
    if (lh_ui_painter_ops_get_fill_rect(ops) != lh_null)
    {
        capabilities |= LH_UI_PAINTER_CAPABILITY_FILL_RECT;
    }
    if (lh_ui_painter_ops_get_draw_text(ops) != lh_null)
    {
        capabilities |= LH_UI_PAINTER_CAPABILITY_TEXT;
    }
    if (lh_ui_painter_ops_get_measure_text(ops) != lh_null)
    {
        capabilities |= LH_UI_PAINTER_CAPABILITY_TEXT_MEASURE;
    }
    if (lh_ui_painter_ops_get_draw_image(ops) != lh_null)
    {
        capabilities |= LH_UI_PAINTER_CAPABILITY_IMAGE;
    }
    if (lh_ui_painter_ops_get_set_opacity(ops) != lh_null)
    {
        capabilities |= LH_UI_PAINTER_CAPABILITY_OPACITY;
    }
    if (lh_ui_painter_ops_get_image_size(ops) != lh_null)
    {
        capabilities |= LH_UI_PAINTER_CAPABILITY_IMAGE_SIZE;
    }
    if (lh_ui_painter_ops_get_font_metrics(ops) != lh_null)
    {
        capabilities |= LH_UI_PAINTER_CAPABILITY_FONT_METRICS;
    }
    if (lh_ui_painter_ops_get_glyph_metrics(ops) != lh_null)
    {
        capabilities |= LH_UI_PAINTER_CAPABILITY_GLYPH_METRICS;
    }
    return capabilities;
}

void
lh_ui_painter_set_clip(lh_ui_painter_t *self, const lh_math_rect_t *clip)
{
    const lh_ui_painter_ops_t *ops = lh_ui_painter_get_ops(self);
    lh_ui_painter_clip_cb callback = lh_ui_painter_ops_get_set_clip(ops);
    if (callback != lh_null)
    {
        callback(lh_ui_painter_get_context(self), clip);
    }
}

void
lh_ui_painter_set_opacity(lh_ui_painter_t *self, lh_u8_t opacity)
{
    const lh_ui_painter_ops_t *ops = lh_ui_painter_get_ops(self);
    lh_ui_painter_opacity_cb callback = lh_ui_painter_ops_get_set_opacity(ops);
    if (callback != lh_null)
    {
        callback(lh_ui_painter_get_context(self), opacity);
    }
}

void
lh_ui_painter_fill_rect(lh_ui_painter_t *self, const lh_math_rect_t *bounds, lh_u32_t rgba)
{
    const lh_ui_painter_ops_t *ops = lh_ui_painter_get_ops(self);
    lh_ui_painter_fill_rect_cb callback = lh_ui_painter_ops_get_fill_rect(ops);
    if (callback != lh_null)
    {
        callback(lh_ui_painter_get_context(self), bounds, rgba);
    }
}

void
lh_ui_painter_draw_text(lh_ui_painter_t *self, const lh_math_rect_t *bounds, const char *utf8,
                        lh_u16_t length, lh_u16_t font, lh_u32_t rgba, lh_ui_text_align_t align)
{
    const lh_ui_painter_ops_t *ops = lh_ui_painter_get_ops(self);
    lh_ui_painter_text_cb callback = lh_ui_painter_ops_get_draw_text(ops);
    if (callback != lh_null)
    {
        callback(lh_ui_painter_get_context(self), bounds, utf8, length, font, rgba, (lh_u8_t)align);
    }
}

lh_bool_t
lh_ui_painter_try_measure_text(lh_ui_painter_t *self, const char *utf8, lh_u16_t length,
                               lh_u16_t font, lh_u16_t *width, lh_u16_t *height)
{
    const lh_ui_painter_ops_t *ops = lh_ui_painter_get_ops(self);
    lh_ui_painter_measure_text_cb callback = lh_ui_painter_ops_get_measure_text(ops);
    lh_u16_t measured_width, measured_height;
    if (callback == lh_null || width == lh_null || height == lh_null ||
        (utf8 == lh_null && length != 0))
    {
        return lh_bool_false;
    }
    if (!callback(lh_ui_painter_get_context(self), utf8, length, font, &measured_width,
                  &measured_height))
    {
        return lh_bool_false;
    }
    *width = measured_width;
    *height = measured_height;
    return lh_bool_true;
}

lh_bool_t
lh_ui_painter_try_get_font_metrics(lh_ui_painter_t *self, lh_u16_t font, lh_u16_t *ascent,
                                   lh_u16_t *descent, lh_u16_t *line_gap)
{
    lh_ui_painter_font_metrics_cb callback =
        lh_ui_painter_ops_get_font_metrics(lh_ui_painter_get_ops(self));
    lh_u16_t measured_ascent, measured_descent, measured_line_gap;
    if (callback == lh_null || ascent == lh_null || descent == lh_null || line_gap == lh_null ||
        !callback(lh_ui_painter_get_context(self), font, &measured_ascent, &measured_descent,
                  &measured_line_gap))
    {
        return lh_bool_false;
    }
    *ascent = measured_ascent;
    *descent = measured_descent;
    *line_gap = measured_line_gap;
    return lh_bool_true;
}

lh_bool_t
lh_ui_painter_try_get_glyph_metrics(lh_ui_painter_t *self, lh_u16_t font, lh_u32_t codepoint,
                                    lh_u16_t *advance, lh_s16_t *bearing_x, lh_s16_t *bearing_y,
                                    lh_u16_t *width, lh_u16_t *height)
{
    lh_ui_painter_glyph_metrics_cb callback =
        lh_ui_painter_ops_get_glyph_metrics(lh_ui_painter_get_ops(self));
    lh_u16_t measured_advance, measured_width, measured_height;
    lh_s16_t measured_bearing_x, measured_bearing_y;
    if (callback == lh_null || advance == lh_null || bearing_x == lh_null || bearing_y == lh_null ||
        width == lh_null || height == lh_null || codepoint > 0x10FFFFu ||
        (codepoint >= 0xD800u && codepoint <= 0xDFFFu) ||
        !callback(lh_ui_painter_get_context(self), font, codepoint, &measured_advance,
                  &measured_bearing_x, &measured_bearing_y, &measured_width, &measured_height))
    {
        return lh_bool_false;
    }
    *advance = measured_advance;
    *bearing_x = measured_bearing_x;
    *bearing_y = measured_bearing_y;
    *width = measured_width;
    *height = measured_height;
    return lh_bool_true;
}

void
lh_ui_painter_draw_image(lh_ui_painter_t *self, const lh_math_rect_t *bounds, lh_u16_t image)
{
    const lh_ui_painter_ops_t *ops = lh_ui_painter_get_ops(self);
    lh_ui_painter_image_cb callback = lh_ui_painter_ops_get_draw_image(ops);
    if (callback != lh_null)
    {
        callback(lh_ui_painter_get_context(self), bounds, image);
    }
}

lh_bool_t
lh_ui_painter_try_get_image_size(lh_ui_painter_t *self, lh_u16_t image, lh_u16_t *width,
                                 lh_u16_t *height)
{
    lh_ui_painter_image_size_cb callback =
        lh_ui_painter_ops_get_image_size(lh_ui_painter_get_ops(self));
    lh_u16_t measured_width, measured_height;
    if (callback == lh_null || width == lh_null || height == lh_null)
    {
        return lh_bool_false;
    }
    if (!callback(lh_ui_painter_get_context(self), image, &measured_width, &measured_height) ||
        measured_width == 0 || measured_height == 0)
    {
        return lh_bool_false;
    }
    *width = measured_width;
    *height = measured_height;
    return lh_bool_true;
}

void
lh_ui_painter_draw_shadow(lh_ui_painter_t *self, const lh_math_rect_t *bounds, lh_s8_t offset_x,
                          lh_s8_t offset_y, lh_u32_t rgba)
{
    lh_s16_t x = lh_math_rect_get_x(bounds);
    lh_s16_t y = lh_math_rect_get_y(bounds);
    lh_math_rect_t shadow;

    if ((rgba & 0xFFu) == 0 || (offset_x == 0 && offset_y == 0))
    {
        return;
    }
    if (lh_interval_closed_is_add_overflow(x, offset_x, LH_S16_T_MIN, LH_S16_T_MAX) ||
        lh_interval_closed_is_add_overflow(y, offset_y, LH_S16_T_MIN, LH_S16_T_MAX))
    {
        return;
    }
    x = (lh_s16_t)(x + offset_x);
    y = (lh_s16_t)(y + offset_y);
    lh_math_rect_init(&shadow, x, y, lh_math_rect_get_width(bounds), lh_math_rect_get_height(bounds));
    lh_ui_painter_fill_rect(self, &shadow, rgba);
}
