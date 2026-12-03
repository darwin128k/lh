/** @file checkbox.c @brief Focusable boolean checkbox widget. */

#include <lh/ui/checkbox.h>

#include <lh/core/math.h>
#include <lh/ui/box.h>

static const lh_ui_object_class_t lh_ui_checkbox_class = {lh_ui_checkbox_paint,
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
lh_ui_checkbox_get_object_mut(lh_ui_checkbox_t *self)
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

void
lh_ui_checkbox_set_length(lh_ui_checkbox_t *self, lh_u16_t length)
{
    self->length = length;
}

lh_ui_checkbox_changed_cb
lh_ui_checkbox_get_changed(const lh_ui_checkbox_t *self)
{
    return self->changed;
}

void *
lh_ui_checkbox_get_context(const lh_ui_checkbox_t *self)
{
    return self->context;
}

void
lh_ui_checkbox_set_context(lh_ui_checkbox_t *self, void *context)
{
    self->context = context;
}

void
lh_ui_checkbox_set_text(lh_ui_checkbox_t *self, const char *text)
{
    self->text = text;
}

void
lh_ui_checkbox_set_checked(lh_ui_checkbox_t *self, lh_bool_t checked)
{
    self->checked = checked;
}

void
lh_ui_checkbox_set_changed(lh_ui_checkbox_t *self, lh_ui_checkbox_changed_cb changed)
{
    self->changed = changed;
}

void
lh_ui_checkbox_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                     const lh_math_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_checkbox_t *self = (const lh_ui_checkbox_t *)object;
    const lh_ui_style_t *style = lh_ui_object_get_style(object);
    lh_math_rect_t marker_bounds, text_bounds;
    lh_u16_t marker_width = 32, marker_height, text_width = 0;
    static const char unchecked_marker[] = "[ ] ";
    static const char checked_marker[] = "[X] ";
    const char *marker;

    lh_math_rect_t content;
    if (!lh_ui_box_try_paint_object(painter, object, bounds, focused, &content))
    {
        return;
    }
    lh_u32_t foreground;
    lh_ui_style_get_colors(style, lh_ui_object_get_style_state(object, focused), &foreground,
                           lh_null);
    lh_s32_t x = lh_math_rect_get_x(&content);
    const lh_s16_t y = lh_math_rect_get_y(&content);
    lh_u16_t content_width = lh_math_rect_get_width(&content);
    const lh_u16_t content_height = lh_math_rect_get_height(&content);

    marker = lh_ui_checkbox_is_checked(self) ? checked_marker : unchecked_marker;
    lh_ui_text_align_t align = lh_ui_style_resolve_align(style);
    if (lh_ui_painter_try_measure_text(painter, marker, 4, lh_ui_style_resolve_font(style),
                                       &marker_width, &marker_height))
    {
        (void)lh_ui_painter_try_measure_text(
            painter, lh_ui_checkbox_get_text(self), lh_ui_checkbox_get_length(self),
            lh_ui_style_resolve_font(style), &text_width, &marker_height);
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
    lh_math_rect_init(&marker_bounds, (lh_s16_t)x, y, marker_width, content_height);
    lh_ui_painter_draw_text(painter, &marker_bounds, marker, 4, lh_ui_style_resolve_font(style),
                            foreground, LH_UI_TEXT_ALIGN_LEFT);
    x += marker_width;
    content_width = content_width > marker_width ? (lh_u16_t)(content_width - marker_width) : 0;
    x = lh_math_min(x, LH_S16_T_MAX);
    lh_math_rect_init(&text_bounds, (lh_s16_t)x, y, content_width, content_height);
    lh_ui_painter_draw_text(painter, &text_bounds, lh_ui_checkbox_get_text(self),
                            lh_ui_checkbox_get_length(self), lh_ui_style_resolve_font(style),
                            foreground, LH_UI_TEXT_ALIGN_LEFT);
}

void
lh_ui_checkbox_change_checked(lh_ui_checkbox_t *self, lh_bool_t checked)
{
    checked = checked ? lh_bool_true : lh_bool_false;
    if (lh_ui_checkbox_is_checked(self) == checked)
    {
        return;
    }
    lh_ui_checkbox_set_checked(self, checked);
    lh_ui_object_invalidate(lh_ui_checkbox_get_object_mut(self));
    if (lh_ui_checkbox_get_changed(self) != lh_null)
    {
        lh_ui_checkbox_get_changed(self)(lh_ui_checkbox_get_context(self), self, checked);
    }
}

void
lh_ui_checkbox_change_text(lh_ui_checkbox_t *self, const char *text, lh_u16_t length)
{
    if (lh_ui_checkbox_get_text(self) == text && lh_ui_checkbox_get_length(self) == length)
    {
        return;
    }
    lh_ui_checkbox_set_text(self, text);
    lh_ui_checkbox_set_length(self, length);
    lh_ui_object_invalidate(lh_ui_checkbox_get_object_mut(self));
}

void
lh_ui_checkbox_bind_changed(lh_ui_checkbox_t *self, lh_ui_checkbox_changed_cb callback,
                            void *context)
{
    lh_ui_checkbox_set_changed(self, callback);
    lh_ui_checkbox_set_context(self, context);
}

void
lh_ui_checkbox_activate_object(lh_ui_object_t *object)
{
    lh_ui_checkbox_t *self = (lh_ui_checkbox_t *)object;
    if (lh_ui_object_is_enabled(object))
    {
        lh_ui_checkbox_change_checked(self, (lh_bool_t)!lh_ui_checkbox_is_checked(self));
    }
}

void
lh_ui_checkbox_init(lh_ui_checkbox_t *self, const lh_math_rect_t *bounds, const char *text,
                    lh_u16_t length, const lh_ui_style_t *style)
{
    lh_ui_object_init(lh_ui_checkbox_get_object_mut(self), bounds);
    lh_ui_object_set_class(lh_ui_checkbox_get_object_mut(self), &lh_ui_checkbox_class);
    lh_ui_object_change_style(lh_ui_checkbox_get_object_mut(self), style);
    lh_ui_object_set_focusable(lh_ui_checkbox_get_object_mut(self), lh_bool_true);
    lh_ui_checkbox_set_checked(self, lh_bool_false);
    lh_ui_checkbox_set_changed(self, lh_null);
    lh_ui_checkbox_set_context(self, lh_null);
    lh_ui_checkbox_set_text(self, lh_null);
    lh_ui_checkbox_set_length(self, 0);
    lh_ui_checkbox_change_text(self, text, length);
}
