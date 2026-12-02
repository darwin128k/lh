/** @file panel.c @brief Palette-based panel background and shadow. */

#include <lh/ui/panel.h>

#include <lh/core/util/addr.h>

lh_ui_object_t *
lh_ui_panel_get_object_mut(lh_ui_panel_t *self)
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

lh_u32_t
lh_ui_panel_get_shadow_color(const lh_ui_panel_t *self)
{
    return self->shadow_color;
}

void
lh_ui_panel_set_shadow_color(lh_ui_panel_t *self, lh_u32_t shadow_color)
{
    self->shadow_color = shadow_color;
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

lh_u8_t
lh_ui_panel_get_shadow_x(const lh_ui_panel_t *self)
{
    return self->shadow_x;
}

void
lh_ui_panel_set_shadow_x(lh_ui_panel_t *self, lh_u8_t shadow_x)
{
    self->shadow_x = shadow_x;
}

lh_u8_t
lh_ui_panel_get_shadow_y(const lh_ui_panel_t *self)
{
    return self->shadow_y;
}

void
lh_ui_panel_set_shadow_y(lh_ui_panel_t *self, lh_u8_t shadow_y)
{
    self->shadow_y = shadow_y;
}

void
lh_ui_panel_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                  const lh_ui_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_panel_t *self = (const lh_ui_panel_t *)object;
    lh_u16_t width = lh_ui_rect_get_width(bounds);
    lh_u16_t height = lh_ui_rect_get_height(bounds);
    lh_s16_t x = lh_ui_rect_get_x(bounds);
    lh_s16_t y = lh_ui_rect_get_y(bounds);
    lh_ui_rect_t face;
    const lh_ui_style_t *style = lh_ui_object_get_style(object);

    (void)focused;

    if ((lh_ui_panel_get_shadow_color(self) & 0xFFu) == 0 && style != lh_null)
    {
        lh_s8_t shadow_x, shadow_y;
        lh_u32_t shadow_color;
        lh_ui_style_get_shadow(style, &shadow_x, &shadow_y, &shadow_color);
        lh_ui_painter_draw_shadow(painter, bounds, shadow_x, shadow_y, shadow_color);
    }

    if ((lh_ui_panel_get_shadow_color(self) & 0xFFu) != 0 &&
        (lh_ui_panel_get_shadow_x(self) != 0 || lh_ui_panel_get_shadow_y(self) != 0) &&
        width > lh_ui_panel_get_shadow_x(self) && height > lh_ui_panel_get_shadow_y(self))
    {
        lh_s32_t shadow_x = (lh_s32_t)x + lh_ui_panel_get_shadow_x(self);
        lh_s32_t shadow_y = (lh_s32_t)y + lh_ui_panel_get_shadow_y(self);
        width -= lh_ui_panel_get_shadow_x(self);
        height -= lh_ui_panel_get_shadow_y(self);
        if (shadow_x <= LH_S16_T_MAX && shadow_y <= LH_S16_T_MAX)
        {
            lh_ui_rect_t shadow;
            lh_ui_rect_set(&shadow, (lh_s16_t)shadow_x, (lh_s16_t)shadow_y, width, height);
            lh_ui_painter_fill_rect(painter, &shadow, lh_ui_panel_get_shadow_color(self));
        }
    }

    if (lh_ui_panel_get_color_count(self) != 0)
    {
        lh_ui_rect_set(&face, x, y, width, height);
        lh_ui_painter_fill_gradient(painter, &face, lh_ui_panel_get_palette(self),
                                    lh_ui_panel_get_color_count(self));
    }
}

static const lh_ui_object_class_t lh_ui_panel_class = {lh_ui_panel_paint, lh_null, lh_null, lh_null,
                                                       lh_null,           lh_null, lh_null, lh_null,
                                                       lh_null,           lh_null};

void
lh_ui_panel_init(lh_ui_panel_t *self, const lh_ui_rect_t *bounds)
{
    lh_ui_object_init(lh_ui_panel_get_object_mut(self), bounds);
    lh_ui_object_set_class(lh_ui_panel_get_object_mut(self), &lh_ui_panel_class);
    lh_ui_object_set_style_shadow_enabled(lh_ui_panel_get_object_mut(self), lh_bool_true);
    lh_ui_panel_set_palette(self, lh_null);
    lh_ui_panel_set_color_count(self, 0);
    lh_ui_panel_set_shadow_x(self, 0);
    lh_ui_panel_set_shadow_y(self, 0);
    lh_ui_panel_set_shadow_color(self, 0);
}

void
lh_ui_panel_set_background(lh_ui_panel_t *self, const lh_u32_t *palette, lh_u8_t color_count)
{
    lh_ui_panel_set_palette(self, palette);
    lh_ui_panel_set_color_count(self, color_count);
    lh_ui_object_invalidate(lh_ui_panel_get_object_mut(self));
}

void
lh_ui_panel_set_shadow(lh_ui_panel_t *self, lh_u8_t x, lh_u8_t y, lh_u32_t rgba)
{
    const lh_ui_style_t *style;
    lh_s8_t style_x = 0, style_y = 0;
    lh_u32_t style_color = 0;

    if (lh_ui_panel_get_shadow_x(self) == x && lh_ui_panel_get_shadow_y(self) == y &&
        lh_ui_panel_get_shadow_color(self) == rgba)
    {
        return;
    }
    lh_ui_panel_set_shadow_x(self, x);
    lh_ui_panel_set_shadow_y(self, y);
    lh_ui_panel_set_shadow_color(self, rgba);
    if ((rgba & 0xFFu) != 0)
    {
        lh_ui_object_set_paint_outsets(lh_ui_panel_get_object_mut(self), 0, x, y, 0);
    }
    else
    {
        style = lh_ui_object_get_style(lh_ui_panel_get_object_mut(self));
        if (style != lh_null)
        {
            lh_ui_style_get_shadow(style, &style_x, &style_y, &style_color);
        }
        if ((style_color & 0xFFu) == 0)
        {
            style_x = style_y = 0;
        }
        lh_ui_object_set_paint_outsets(
            lh_ui_panel_get_object_mut(self), style_y < 0 ? (lh_u8_t)-style_y : 0,
            style_x > 0 ? (lh_u8_t)style_x : 0, style_y > 0 ? (lh_u8_t)style_y : 0,
            style_x < 0 ? (lh_u8_t)-style_x : 0);
    }
    lh_ui_object_invalidate(lh_ui_panel_get_object_mut(self));
}
