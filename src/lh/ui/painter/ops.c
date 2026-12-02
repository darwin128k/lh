/** @file ops.c @brief Accessors for UI painter backend operations. */

#include <lh/ui/painter/ops.h>

lh_ui_painter_clip_cb
lh_ui_painter_ops_get_set_clip(const lh_ui_painter_ops_t *self)
{
    return self->set_clip;
}

void
lh_ui_painter_ops_set_set_clip(lh_ui_painter_ops_t *self, lh_ui_painter_clip_cb callback)
{
    self->set_clip = callback;
}

lh_ui_painter_fill_rect_cb
lh_ui_painter_ops_get_fill_rect(const lh_ui_painter_ops_t *self)
{
    return self->fill_rect;
}

void
lh_ui_painter_ops_set_fill_rect(lh_ui_painter_ops_t *self, lh_ui_painter_fill_rect_cb callback)
{
    self->fill_rect = callback;
}

lh_ui_painter_text_cb
lh_ui_painter_ops_get_draw_text(const lh_ui_painter_ops_t *self)
{
    return self->draw_text;
}

void
lh_ui_painter_ops_set_draw_text(lh_ui_painter_ops_t *self, lh_ui_painter_text_cb callback)
{
    self->draw_text = callback;
}

lh_ui_painter_measure_text_cb
lh_ui_painter_ops_get_measure_text(const lh_ui_painter_ops_t *self)
{
    return self->measure_text;
}

void
lh_ui_painter_ops_set_measure_text(lh_ui_painter_ops_t *self,
                                   lh_ui_painter_measure_text_cb callback)
{
    self->measure_text = callback;
}

lh_ui_painter_image_cb
lh_ui_painter_ops_get_draw_image(const lh_ui_painter_ops_t *self)
{
    return self->draw_image;
}

void
lh_ui_painter_ops_set_draw_image(lh_ui_painter_ops_t *self, lh_ui_painter_image_cb callback)
{
    self->draw_image = callback;
}

lh_ui_painter_opacity_cb
lh_ui_painter_ops_get_set_opacity(const lh_ui_painter_ops_t *self)
{
    return self->set_opacity;
}

void
lh_ui_painter_ops_set_set_opacity(lh_ui_painter_ops_t *self,
                                  lh_ui_painter_opacity_cb callback)
{
    self->set_opacity = callback;
}

lh_ui_painter_image_size_cb
lh_ui_painter_ops_get_image_size(const lh_ui_painter_ops_t *self)
{
    return self->get_image_size;
}

void
lh_ui_painter_ops_set_image_size(lh_ui_painter_ops_t *self,
                                 lh_ui_painter_image_size_cb callback)
{
    self->get_image_size = callback;
}

lh_ui_painter_font_metrics_cb
lh_ui_painter_ops_get_font_metrics(const lh_ui_painter_ops_t *self)
{
    return self->get_font_metrics;
}

void
lh_ui_painter_ops_set_font_metrics(lh_ui_painter_ops_t *self,
                                   lh_ui_painter_font_metrics_cb callback)
{
    self->get_font_metrics = callback;
}

lh_ui_painter_glyph_metrics_cb
lh_ui_painter_ops_get_glyph_metrics(const lh_ui_painter_ops_t *self)
{
    return self->get_glyph_metrics;
}

void
lh_ui_painter_ops_set_glyph_metrics(lh_ui_painter_ops_t *self,
                                    lh_ui_painter_glyph_metrics_cb callback)
{
    self->get_glyph_metrics = callback;
}
