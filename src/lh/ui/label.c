/** @file label.c @brief Text widget and its generic painter callback. */

#include <lh/ui/label.h>

#include <lh/core/util/addr.h>
#include <lh/core/math.h>

static const lh_ui_object_class_t lh_ui_label_class = {lh_ui_label_paint, lh_null, lh_null, lh_null,
                                                       lh_null,           lh_null, lh_null, lh_null,
                                                       lh_null,           lh_null};

lh_ui_object_t *
lh_ui_label_get_object_mut(lh_ui_label_t *self)
{
    return &self->object;
}

const char *
lh_ui_label_get_text(const lh_ui_label_t *self)
{
    return self->text;
}

lh_u16_t
lh_ui_label_get_length(const lh_ui_label_t *self)
{
    return self->length;
}

const lh_ui_object_t *
lh_ui_label_get_object(const lh_ui_label_t *self)
{
    return lh_addr_of(self->object);
}

void
lh_ui_label_set_length(lh_ui_label_t *self, lh_u16_t length)
{
    self->length = length;
}

void
lh_ui_label_set_text(lh_ui_label_t *self, const char *text)
{
    self->text = text;
}

void
lh_ui_label_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                  const lh_ui_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_label_t *self = (const lh_ui_label_t *)object;
    const lh_ui_style_t *style = lh_ui_object_get_style(object);
    lh_ui_style_state_t state = lh_ui_object_get_style_state(object, focused);
    lh_ui_rect_t content;
    lh_s32_t x;
    lh_s32_t y;
    lh_u16_t horizontal;
    lh_u16_t vertical;
    lh_u8_t padding_top, padding_right, padding_bottom, padding_left;
    lh_u32_t foreground, background;

    if (style == lh_null)
    {
        return;
    }
    lh_ui_style_get_colors(style, state, &foreground, &background);
    lh_ui_style_get_padding(style, &padding_top, &padding_right, &padding_bottom, &padding_left);
    if (background != 0)
    {
        lh_ui_painter_fill_rect(painter, bounds, background);
    }

    horizontal = (lh_u16_t)padding_left + padding_right;
    vertical = (lh_u16_t)padding_top + padding_bottom;
    x = (lh_s32_t)lh_ui_rect_get_x(bounds) + padding_left;
    y = (lh_s32_t)lh_ui_rect_get_y(bounds) + padding_top;
    x = lh_math_clamp(x, LH_S16_T_MIN, LH_S16_T_MAX);
    y = lh_math_clamp(y, LH_S16_T_MIN, LH_S16_T_MAX);
    lh_ui_rect_set(&content, (lh_s16_t)x, (lh_s16_t)y,
                   lh_ui_rect_get_width(bounds) > horizontal
                       ? (lh_u16_t)(lh_ui_rect_get_width(bounds) - horizontal)
                       : 0,
                   lh_ui_rect_get_height(bounds) > vertical
                       ? (lh_u16_t)(lh_ui_rect_get_height(bounds) - vertical)
                       : 0);
    lh_ui_painter_draw_text(painter, &content, lh_ui_label_get_text(self),
                            lh_ui_label_get_length(self), lh_ui_style_resolve_font(style),
                            foreground, lh_ui_style_resolve_align(style));
}

const lh_ui_object_t *
lh_ui_label_get_object_const(const lh_ui_label_t *self)
{
    return lh_ui_label_get_object(self);
}

lh_bool_t
lh_ui_label_measure(lh_ui_label_t *self, lh_ui_painter_t *painter)
{
    const lh_ui_style_t *style = lh_ui_object_get_style(lh_ui_label_get_object_mut(self));
    lh_u16_t text_width, text_height;
    lh_u16_t ascent, descent, line_gap;
    lh_u8_t top, right, bottom, left;
    lh_u32_t width, height, baseline;

    if (style == lh_null || !lh_ui_painter_try_measure_text(
                                painter, lh_ui_label_get_text(self), lh_ui_label_get_length(self),
                                lh_ui_style_resolve_font(style), &text_width, &text_height))
    {
        return lh_bool_false;
    }
    lh_ui_style_get_padding(style, &top, &right, &bottom, &left);
    width = (lh_u32_t)text_width + left + right;
    height = (lh_u32_t)text_height + top + bottom;
    if (width > LH_U16_T_MAX || height > LH_U16_T_MAX)
    {
        return lh_bool_false;
    }
    lh_ui_object_set_preferred_size(lh_ui_label_get_object_mut(self), (lh_u16_t)width,
                                    (lh_u16_t)height);
    if (lh_ui_painter_try_get_font_metrics(painter, lh_ui_style_resolve_font(style), &ascent,
                                           &descent, &line_gap))
    {
        (void)descent;
        (void)line_gap;
        baseline = (lh_u32_t)top + ascent;
        lh_ui_object_change_baseline(
            lh_ui_label_get_object_mut(self),
            baseline < LH_UI_OBJECT_NO_BASELINE ? (lh_u16_t)baseline : LH_UI_OBJECT_NO_BASELINE);
    }
    else
    {
        lh_ui_object_change_baseline(lh_ui_label_get_object_mut(self), LH_UI_OBJECT_NO_BASELINE);
    }
    return lh_bool_true;
}

void
lh_ui_label_init(lh_ui_label_t *self, const lh_ui_rect_t *bounds, const char *utf8, lh_u16_t length,
                 const lh_ui_style_t *style)
{
    lh_ui_object_init(lh_ui_label_get_object_mut(self), bounds);
    lh_ui_object_set_class(lh_ui_label_get_object_mut(self), &lh_ui_label_class);
    lh_ui_object_change_style(lh_ui_label_get_object_mut(self), style);
    lh_ui_label_set_text(self, utf8);
    lh_ui_label_set_length(self, length);
}

void
lh_ui_label_change_text(lh_ui_label_t *self, const char *utf8, lh_u16_t length)
{
    if (lh_ui_label_get_text(self) == utf8 && lh_ui_label_get_length(self) == length)
    {
        return;
    }
    lh_ui_label_set_text(self, utf8);
    lh_ui_label_set_length(self, length);
    lh_ui_object_invalidate(lh_ui_label_get_object_mut(self));
}
