/** @file checkbox.c @brief Focusable boolean checkbox widget. */

#include <lh/ui/code.h>

#include <lh/ui/checkbox.h>

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_0
#endif
void
lh_ui_checkbox_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                     const lh_ui_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_checkbox_t *self = (const lh_ui_checkbox_t *)object;
    const lh_ui_style_t *style = lh_ui_object_get_style(object);
    lh_ui_style_state_t state = lh_ui_object_get_style_state(object, focused);
    lh_ui_rect_t marker_bounds, text_bounds;
    lh_s32_t x, y;
    lh_u16_t horizontal, vertical, content_width, content_height;
    lh_u16_t marker_width = 32, marker_height, text_width = 0;
    lh_u8_t top, right, bottom, left;
    lh_u32_t foreground, background;
#if defined(LH_UI_CODE_BANKED)
    static const char unchecked_marker[] LH_UI_DATA_BANK_0 = "[ ] ";
    static const char checked_marker[] LH_UI_DATA_BANK_0 = "[X] ";
#else
    static const char unchecked_marker[] = "[ ] ";
    static const char checked_marker[] = "[X] ";
#endif
    const char *marker;
    lh_ui_text_align_t align;

    if (style == lh_null)
    {
        return;
    }
    lh_ui_style_get_colors(style, state, &foreground, &background);
    lh_ui_style_get_padding(style, &top, &right, &bottom, &left);
    if (background != 0)
    {
        lh_ui_painter_fill_rect(painter, bounds, background);
    }

    horizontal = (lh_u16_t)left + right;
    vertical = (lh_u16_t)top + bottom;
    content_width = lh_ui_rect_get_width(bounds) > horizontal
                        ? (lh_u16_t)(lh_ui_rect_get_width(bounds) - horizontal)
                        : 0;
    content_height = lh_ui_rect_get_height(bounds) > vertical
                         ? (lh_u16_t)(lh_ui_rect_get_height(bounds) - vertical)
                         : 0;
    x = (lh_s32_t)lh_ui_rect_get_x(bounds) + left;
    y = (lh_s32_t)lh_ui_rect_get_y(bounds) + top;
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
    marker = self->checked ? checked_marker : unchecked_marker;
    align = lh_ui_style_get_align(style);
    if (lh_ui_painter_try_measure_text(painter, marker, 4, lh_ui_style_get_font(style),
                                       &marker_width, &marker_height))
    {
        (void)lh_ui_painter_try_measure_text(
            painter, lh_ui_checkbox_get_text(self), lh_ui_checkbox_get_length(self),
            lh_ui_style_get_font(style), &text_width, &marker_height);
    }
    lh_u32_t total_width = (lh_u32_t)marker_width + text_width;
    if (total_width > content_width)
    {
        total_width = content_width;
    }
    if (align == LH_UI_TEXT_ALIGN_CENTER && total_width < content_width)
    {
        x += (content_width - total_width) / 2;
    }
    else if (align == LH_UI_TEXT_ALIGN_RIGHT && total_width < content_width)
    {
        x += content_width - total_width;
    }
    if (marker_width > content_width)
    {
        marker_width = content_width;
    }
    lh_ui_rect_set(&marker_bounds, (lh_s16_t)x, (lh_s16_t)y, marker_width, content_height);
    lh_ui_painter_draw_text(painter, &marker_bounds, marker, 4, lh_ui_style_get_font(style),
                            foreground, LH_UI_TEXT_ALIGN_LEFT);
    x += marker_width;
    content_width = content_width > marker_width ? (lh_u16_t)(content_width - marker_width) : 0;
    if (x > 32767L)
    {
        x = 32767L;
    }
    lh_ui_rect_set(&text_bounds, (lh_s16_t)x, (lh_s16_t)y, content_width, content_height);
    lh_ui_painter_draw_text(painter, &text_bounds, lh_ui_checkbox_get_text(self),
                            lh_ui_checkbox_get_length(self), lh_ui_style_get_font(style),
                            foreground, LH_UI_TEXT_ALIGN_LEFT);
}

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_0
#endif
void
lh_ui_checkbox_activate_object(lh_ui_object_t *object)
{
    lh_ui_checkbox_t *self = (lh_ui_checkbox_t *)object;
    if (lh_ui_object_is_enabled(object))
    {
        lh_ui_checkbox_set_checked(self, (lh_bool_t)!self->checked);
    }
}

#if defined(LH_UI_CODE_BANKED)
static const lh_ui_object_class_t lh_ui_checkbox_class LH_UI_DATA_BANK_0 = {
#else
static const lh_ui_object_class_t lh_ui_checkbox_class = {
#endif
    lh_ui_checkbox_paint,
    lh_null,
    lh_ui_checkbox_activate_object,
    lh_null,
    lh_null,
    lh_null,
    lh_null,
    lh_null,
    lh_null,
    lh_null};

lh_ui_object_t *
lh_ui_checkbox_get_object(lh_ui_checkbox_t *self)
{
    return &self->object;
}

const char *
lh_ui_checkbox_get_text(const lh_ui_checkbox_t *self)
{
    return self->text;
}

lh_u16_t
lh_ui_checkbox_get_length(const lh_ui_checkbox_t *self)
{
    return self->length;
}

lh_bool_t
lh_ui_checkbox_is_checked(const lh_ui_checkbox_t *self)
{
    return self->checked;
}

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_0
#endif
void
lh_ui_checkbox_set_checked(lh_ui_checkbox_t *self, lh_bool_t checked)
{
    checked = checked ? lh_bool_true : lh_bool_false;
    if (self->checked == checked)
    {
        return;
    }
    self->checked = checked;
    lh_ui_object_invalidate(&self->object);
    if (self->changed != lh_null)
    {
        self->changed(self->context, self, checked);
    }
}

void
lh_ui_checkbox_set_text(lh_ui_checkbox_t *self, const char *text, lh_u16_t length)
{
    if (self->text == text && self->length == length)
    {
        return;
    }
    self->text = text;
    self->length = length;
    lh_ui_object_invalidate(&self->object);
}

void
lh_ui_checkbox_set_changed(lh_ui_checkbox_t *self, lh_ui_checkbox_changed_cb callback,
                           void *context)
{
    self->changed = callback;
    self->context = context;
}

void
lh_ui_checkbox_init(lh_ui_checkbox_t *self, const lh_ui_rect_t *bounds, const char *text,
                    lh_u16_t length, const lh_ui_style_t *style)
{
    lh_ui_object_init(&self->object, bounds);
    lh_ui_object_set_class(&self->object, &lh_ui_checkbox_class);
    lh_ui_object_set_style(&self->object, style);
    lh_ui_object_set_focusable(&self->object, lh_bool_true);
    self->checked = lh_bool_false;
    self->changed = lh_null;
    self->context = lh_null;
    self->text = lh_null;
    self->length = 0;
    lh_ui_checkbox_set_text(self, text, length);
}
