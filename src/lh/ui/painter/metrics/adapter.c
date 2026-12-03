/** @file adapter.c @brief Forward drawing and measure through glyph metrics. */

#include <lh/ui/painter/metrics/adapter.h>
#include <lh/core/null.h>

#include <lh/core/util/addr.h>

lh_ui_painter_t *
lh_ui_painter_metrics_adapter_get_source(const lh_ui_painter_metrics_adapter_t *self)
{
    return self->source;
}

const lh_ui_painter_ops_t *
lh_ui_painter_metrics_adapter_get_ops(const lh_ui_painter_metrics_adapter_t *self)
{
    return &self->ops;
}

lh_ui_painter_t *
lh_ui_painter_metrics_adapter_get_painter_mut(lh_ui_painter_metrics_adapter_t *self)
{
    return lh_addr_of(self->painter);
}

void
lh_ui_painter_metrics_adapter_set_ops(lh_ui_painter_metrics_adapter_t *self,
                                      lh_ui_painter_ops_t ops)
{
    self->ops = ops;
}

void
lh_ui_painter_metrics_adapter_set_source(lh_ui_painter_metrics_adapter_t *self,
                                         lh_ui_painter_t *source)
{
    self->source = source;
}

void
lh_ui_painter_metrics_adapter_on_set_clip(void *context, const lh_math_rect_t *clip)
{
    lh_ui_painter_metrics_adapter_t *self = (lh_ui_painter_metrics_adapter_t *)context;
    lh_ui_painter_set_clip(lh_ui_painter_metrics_adapter_get_source(self), clip);
}

void
lh_ui_painter_metrics_adapter_on_fill_rect(void *context, const lh_math_rect_t *bounds, lh_u32_t rgba)
{
    lh_ui_painter_metrics_adapter_t *self = (lh_ui_painter_metrics_adapter_t *)context;
    lh_ui_painter_fill_rect(lh_ui_painter_metrics_adapter_get_source(self), bounds, rgba);
}

void
lh_ui_painter_metrics_adapter_on_draw_text(void *context, const lh_math_rect_t *bounds,
                                           const char *utf8, lh_u16_t length, lh_u16_t font,
                                           lh_u32_t rgba, lh_u8_t align)
{
    lh_ui_painter_metrics_adapter_t *self = (lh_ui_painter_metrics_adapter_t *)context;
    lh_ui_painter_draw_text(lh_ui_painter_metrics_adapter_get_source(self), bounds, utf8, length,
                            font, rgba, (lh_ui_text_align_t)align);
}

lh_bool_t
lh_ui_painter_metrics_adapter_on_measure_text(void *context, const char *utf8, lh_u16_t length,
                                              lh_u16_t font, lh_u16_t *width, lh_u16_t *height)
{
    lh_ui_painter_metrics_adapter_t *self = (lh_ui_painter_metrics_adapter_t *)context;
    lh_ui_painter_t *source = lh_ui_painter_metrics_adapter_get_source(self);
    lh_u16_t measured_width, measured_height;

    if (width == lh_null || height == lh_null || (utf8 == lh_null && length != 0))
    {
        return lh_bool_false;
    }
    if (!lh_ui_painter_try_measure_text(source, utf8, length, font, &measured_width,
                                        &measured_height) &&
        !lh_ui_painter_try_measure_text_from_glyphs(source, utf8, length, font, &measured_width,
                                                    &measured_height))
    {
        return lh_bool_false;
    }
    *width = measured_width;
    *height = measured_height;
    return lh_bool_true;
}

void
lh_ui_painter_metrics_adapter_on_draw_image(void *context, const lh_math_rect_t *bounds,
                                            lh_u16_t image)
{
    lh_ui_painter_metrics_adapter_t *self = (lh_ui_painter_metrics_adapter_t *)context;
    lh_ui_painter_draw_image(lh_ui_painter_metrics_adapter_get_source(self), bounds, image);
}

void
lh_ui_painter_metrics_adapter_on_set_opacity(void *context, lh_u8_t opacity)
{
    lh_ui_painter_metrics_adapter_t *self = (lh_ui_painter_metrics_adapter_t *)context;
    lh_ui_painter_set_opacity(lh_ui_painter_metrics_adapter_get_source(self), opacity);
}

lh_bool_t
lh_ui_painter_metrics_adapter_on_get_image_size(void *context, lh_u16_t image, lh_u16_t *width,
                                                lh_u16_t *height)
{
    lh_ui_painter_metrics_adapter_t *self = (lh_ui_painter_metrics_adapter_t *)context;
    return lh_ui_painter_try_get_image_size(lh_ui_painter_metrics_adapter_get_source(self), image,
                                            width, height);
}

lh_bool_t
lh_ui_painter_metrics_adapter_on_get_font_metrics(void *context, lh_u16_t font, lh_u16_t *ascent,
                                                  lh_u16_t *descent, lh_u16_t *line_gap)
{
    lh_ui_painter_metrics_adapter_t *self = (lh_ui_painter_metrics_adapter_t *)context;
    return lh_ui_painter_try_get_font_metrics(lh_ui_painter_metrics_adapter_get_source(self), font,
                                              ascent, descent, line_gap);
}

lh_bool_t
lh_ui_painter_metrics_adapter_on_get_glyph_metrics(void *context, lh_u16_t font, lh_u32_t codepoint,
                                                   lh_u16_t *advance, lh_s16_t *bearing_x,
                                                   lh_s16_t *bearing_y, lh_u16_t *width,
                                                   lh_u16_t *height)
{
    lh_ui_painter_metrics_adapter_t *self = (lh_ui_painter_metrics_adapter_t *)context;
    return lh_ui_painter_try_get_glyph_metrics(lh_ui_painter_metrics_adapter_get_source(self), font,
                                               codepoint, advance, bearing_x, bearing_y, width,
                                               height);
}

void
lh_ui_painter_metrics_adapter_change_ops(lh_ui_painter_metrics_adapter_t *self,
                                         const lh_ui_painter_ops_t *ops)
{
    lh_ui_painter_metrics_adapter_set_ops(self, *ops);
    lh_ui_painter_init(lh_ui_painter_metrics_adapter_get_painter_mut(self),
                       lh_ui_painter_metrics_adapter_get_ops(self), self);
}

void
lh_ui_painter_metrics_adapter_bind_ops(lh_ui_painter_metrics_adapter_t *self)
{
    const lh_ui_painter_ops_t *source_ops =
        lh_ui_painter_get_ops(lh_ui_painter_metrics_adapter_get_source(self));
    lh_ui_painter_ops_t ops = {lh_null, lh_null, lh_null, lh_null, lh_null,
                               lh_null, lh_null, lh_null, lh_null};
    lh_bool_t has_font_metrics =
        (lh_bool_t)(lh_ui_painter_ops_get_font_metrics(source_ops) != lh_null);
    lh_bool_t has_glyph_metrics =
        (lh_bool_t)(lh_ui_painter_ops_get_glyph_metrics(source_ops) != lh_null);

    lh_ui_painter_ops_set_set_clip(&ops, lh_ui_painter_ops_get_set_clip(source_ops) != lh_null
                                             ? lh_ui_painter_metrics_adapter_on_set_clip
                                             : lh_null);
    lh_ui_painter_ops_set_fill_rect(&ops, lh_ui_painter_ops_get_fill_rect(source_ops) != lh_null
                                              ? lh_ui_painter_metrics_adapter_on_fill_rect
                                              : lh_null);
    lh_ui_painter_ops_set_draw_text(&ops, lh_ui_painter_ops_get_draw_text(source_ops) != lh_null
                                              ? lh_ui_painter_metrics_adapter_on_draw_text
                                              : lh_null);
    lh_ui_painter_ops_set_measure_text(&ops,
                                       lh_ui_painter_ops_get_measure_text(source_ops) != lh_null ||
                                               (has_font_metrics && has_glyph_metrics)
                                           ? lh_ui_painter_metrics_adapter_on_measure_text
                                           : lh_null);
    lh_ui_painter_ops_set_draw_image(&ops, lh_ui_painter_ops_get_draw_image(source_ops) != lh_null
                                               ? lh_ui_painter_metrics_adapter_on_draw_image
                                               : lh_null);
    lh_ui_painter_ops_set_set_opacity(&ops, lh_ui_painter_ops_get_set_opacity(source_ops) != lh_null
                                                ? lh_ui_painter_metrics_adapter_on_set_opacity
                                                : lh_null);
    lh_ui_painter_ops_set_image_size(&ops, lh_ui_painter_ops_get_image_size(source_ops) != lh_null
                                               ? lh_ui_painter_metrics_adapter_on_get_image_size
                                               : lh_null);
    lh_ui_painter_ops_set_font_metrics(
        &ops, has_font_metrics ? lh_ui_painter_metrics_adapter_on_get_font_metrics : lh_null);
    lh_ui_painter_ops_set_glyph_metrics(
        &ops, has_glyph_metrics ? lh_ui_painter_metrics_adapter_on_get_glyph_metrics : lh_null);
    lh_ui_painter_metrics_adapter_change_ops(self, &ops);
}

void
lh_ui_painter_metrics_adapter_change_source(lh_ui_painter_metrics_adapter_t *self,
                                            lh_ui_painter_t *source)
{
    lh_ui_painter_metrics_adapter_set_source(self, source);
    lh_ui_painter_metrics_adapter_bind_ops(self);
}

void
lh_ui_painter_metrics_adapter_init(lh_ui_painter_metrics_adapter_t *self, lh_ui_painter_t *source)
{
    lh_ui_painter_metrics_adapter_change_source(self, source);
}
