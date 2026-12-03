/** @file panel.c @brief Implementation of `lh/ui/panel.h`. */

#include <lh/ui/panel.h>

#include <lh/ui/box.h>

static const lh_ui_object_class_t lh_ui_panel_class = {lh_ui_panel_paint, lh_null, lh_null, lh_null,
                                                       lh_null,           lh_null, lh_null, lh_null,
                                                       lh_null,           lh_null};

lh_ui_object_t *
lh_ui_panel_get_object_mut(lh_ui_panel_t *self)
{
    return &self->object;
}

const lh_ui_object_t *
lh_ui_panel_get_object(const lh_ui_panel_t *self)
{
    return &self->object;
}

const lh_u32_t *
lh_ui_panel_get_palette(const lh_ui_panel_t *self)
{
    return self->palette;
}

void
lh_ui_panel_set_palette(lh_ui_panel_t *self, const lh_u32_t *palette)
{
    self->palette = palette;
}

lh_u8_t
lh_ui_panel_get_color_count(const lh_ui_panel_t *self)
{
    return self->color_count;
}

void
lh_ui_panel_set_color_count(lh_ui_panel_t *self, lh_u8_t color_count)
{
    self->color_count = color_count;
}

void
lh_ui_panel_get_face(const lh_ui_panel_t *self, const lh_math_rect_t *bounds, lh_math_rect_t *face)
{
    const lh_ui_style_t *style = lh_ui_object_get_style(lh_ui_panel_get_object(self));

    lh_ui_box_get_inner(bounds, lh_null_eq(style) ? 0U : lh_ui_box_get_border_width(style), face);
}

void
lh_ui_panel_init(lh_ui_panel_t *self, const lh_math_rect_t *bounds)
{
    lh_ui_object_init(lh_ui_panel_get_object_mut(self), bounds);
    lh_ui_object_set_class(lh_ui_panel_get_object_mut(self), &lh_ui_panel_class);
    lh_ui_object_set_style_shadow_enabled(lh_ui_panel_get_object_mut(self), lh_bool_true);
    lh_ui_panel_set_palette(self, lh_null);
    lh_ui_panel_set_color_count(self, 0);
}

void
lh_ui_panel_set_background(lh_ui_panel_t *self, const lh_u32_t *palette, lh_u8_t color_count)
{
    lh_ui_panel_set_palette(self, palette);
    lh_ui_panel_set_color_count(self, color_count);
    lh_ui_object_invalidate(lh_ui_panel_get_object_mut(self));
}

void
lh_ui_panel_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                  const lh_math_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_panel_t *self = (const lh_ui_panel_t *)object;
    lh_math_rect_t content;

    /* A panel with no style has no box: only its gradient is laid. */
    (void)lh_ui_box_try_paint_object(painter, object, bounds, focused, &content);
    if (lh_ui_panel_get_color_count(self) == 0U)
    {
        return;
    }
    lh_math_rect_t face;

    lh_ui_panel_get_face(self, bounds, &face);
    lh_ui_painter_fill_gradient(painter, &face, lh_ui_panel_get_palette(self),
                                lh_ui_panel_get_color_count(self));
}
