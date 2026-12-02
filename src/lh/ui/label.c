/** @file label.c @brief Text widget and its generic painter callback. */

#include <lh/ui/label.h>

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
    if (x > 32767L)
    {
        x = 32767L;
    }
    if (x < -32768L)
    {
        x = -32768L;
    }
    if (y > 32767L)
    {
        y = 32767L;
    }
    if (y < -32768L)
    {
        y = -32768L;
    }
    lh_ui_rect_set(&content, (lh_s16_t)x, (lh_s16_t)y,
                   lh_ui_rect_get_width(bounds) > horizontal
                       ? (lh_u16_t)(lh_ui_rect_get_width(bounds) - horizontal)
                       : 0,
                   lh_ui_rect_get_height(bounds) > vertical
                       ? (lh_u16_t)(lh_ui_rect_get_height(bounds) - vertical)
                       : 0);
    lh_ui_painter_draw_text(painter, &content, lh_ui_label_get_text(self),
                            lh_ui_label_get_length(self), lh_ui_style_get_font(style), foreground,
                            lh_ui_style_get_align(style));
}

static const lh_ui_object_class_t lh_ui_label_class = {lh_ui_label_paint, lh_null, lh_null, lh_null,
                                                       lh_null,           lh_null, lh_null, lh_null,
                                                       lh_null,           lh_null};

lh_ui_object_t *
lh_ui_label_get_object(lh_ui_label_t *self)
{
    return &self->object;
}

const lh_ui_object_t *
lh_ui_label_get_object_const(const lh_ui_label_t *self)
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

lh_bool_t
lh_ui_label_measure(lh_ui_label_t *self, lh_ui_painter_t *painter)
{
    const lh_ui_style_t *style = lh_ui_object_get_style(&self->object);
    lh_u16_t text_width, text_height;
    lh_u16_t ascent, descent, line_gap;
    lh_u8_t top, right, bottom, left;
    lh_u32_t width, height, baseline;

    if (style == lh_null ||
        !lh_ui_painter_try_measure_text(painter, self->text, self->length,
                                        lh_ui_style_get_font(style), &text_width, &text_height))
    {
        return lh_bool_false;
    }
    lh_ui_style_get_padding(style, &top, &right, &bottom, &left);
    width = (lh_u32_t)text_width + left + right;
    height = (lh_u32_t)text_height + top + bottom;
    if (width > 65535u || height > 65535u)
    {
        return lh_bool_false;
    }
    lh_ui_object_set_preferred_size(&self->object, (lh_u16_t)width, (lh_u16_t)height);
    if (lh_ui_painter_try_get_font_metrics(painter, lh_ui_style_get_font(style), &ascent, &descent,
                                           &line_gap))
    {
        (void)descent;
        (void)line_gap;
        baseline = (lh_u32_t)top + ascent;
        lh_ui_object_set_baseline(&self->object, baseline < LH_UI_OBJECT_NO_BASELINE
                                                     ? (lh_u16_t)baseline
                                                     : LH_UI_OBJECT_NO_BASELINE);
    }
    else
    {
        lh_ui_object_set_baseline(&self->object, LH_UI_OBJECT_NO_BASELINE);
    }
    return lh_bool_true;
}

void
lh_ui_label_init(lh_ui_label_t *self, const lh_ui_rect_t *bounds, const char *utf8, lh_u16_t length,
                 const lh_ui_style_t *style)
{
    lh_ui_object_init(&self->object, bounds);
    lh_ui_object_set_class(&self->object, &lh_ui_label_class);
    lh_ui_object_set_style(&self->object, style);
    self->text = utf8;
    self->length = length;
}

void
lh_ui_label_set_text(lh_ui_label_t *self, const char *utf8, lh_u16_t length)
{
    if (self->text == utf8 && self->length == length)
    {
        return;
    }
    self->text = utf8;
    self->length = length;
    lh_ui_object_invalidate(&self->object);
}
