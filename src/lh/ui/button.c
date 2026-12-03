/** @file button.c @brief Focusable button widget. */

#include <lh/ui/button.h>

#include <lh/ui/box.h>

static const lh_ui_object_class_t lh_ui_button_class = {lh_ui_button_paint,
                                                        lh_null,
                                                        lh_ui_button_activate_object,
                                                        lh_null,
                                                        lh_null,
                                                        lh_null,
                                                        lh_null,
                                                        lh_null,
                                                        lh_null,
                                                        lh_null};

lh_ui_object_t *
lh_ui_button_get_object_mut(lh_ui_button_t *self)
{
    return &self->object;
}

const char *
lh_ui_button_get_text(const lh_ui_button_t *self)
{
    return self->text;
}

lh_u16_t
lh_ui_button_get_length(const lh_ui_button_t *self)
{
    return self->length;
}

void
lh_ui_button_set_label_text(lh_ui_button_t *self, const char *text)
{
    self->text = text;
}

void
lh_ui_button_set_length(lh_ui_button_t *self, lh_u16_t length)
{
    self->length = length;
}

lh_ui_button_activate_cb
lh_ui_button_get_activate_callback(const lh_ui_button_t *self)
{
    return self->activate_callback;
}

void
lh_ui_button_set_activate_callback(lh_ui_button_t *self, lh_ui_button_activate_cb callback)
{
    self->activate_callback = callback;
}

const void *
lh_ui_button_get_context(const lh_ui_button_t *self)
{
    return self->context;
}

void *
lh_ui_button_get_context_mut(lh_ui_button_t *self)
{
    return self->context;
}

void
lh_ui_button_set_context(lh_ui_button_t *self, void *context)
{
    self->context = context;
}

void
lh_ui_button_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                   const lh_math_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_button_t *self = (const lh_ui_button_t *)object;
    const lh_ui_style_t *style = lh_ui_object_get_style(object);
    lh_math_rect_t content;
    lh_u32_t foreground;

    if (!lh_ui_box_try_paint_object(painter, object, bounds, focused, &content))
    {
        return;
    }
    lh_ui_style_get_colors(style, lh_ui_object_get_style_state(object, focused), &foreground,
                           lh_null);
    lh_ui_painter_draw_text(painter, &content, lh_ui_button_get_text(self),
                            lh_ui_button_get_length(self), lh_ui_style_resolve_font(style),
                            foreground, lh_ui_style_resolve_align(style));
}

void
lh_ui_button_activate_object(lh_ui_object_t *object)
{
    lh_ui_button_t *self = (lh_ui_button_t *)object;
    if (lh_ui_button_get_activate_callback(self) != lh_null && lh_ui_object_is_enabled(object))
    {
        lh_ui_button_get_activate_callback(self)(lh_ui_button_get_context_mut(self), self);
    }
}

void
lh_ui_button_change_text(lh_ui_button_t *self, const char *text, lh_u16_t length)
{
    if (lh_ui_button_get_text(self) == text && lh_ui_button_get_length(self) == length)
    {
        return;
    }
    lh_ui_button_set_label_text(self, text);
    lh_ui_button_set_length(self, length);
    lh_ui_object_invalidate(lh_ui_button_get_object_mut(self));
}

void
lh_ui_button_set_activate(lh_ui_button_t *self, lh_ui_button_activate_cb callback, void *context)
{
    lh_ui_button_set_activate_callback(self, callback);
    lh_ui_button_set_context(self, context);
}

void
lh_ui_button_init(lh_ui_button_t *self, const lh_math_rect_t *bounds, const char *text,
                  lh_u16_t length, const lh_ui_style_t *style)
{
    lh_ui_object_init(lh_ui_button_get_object_mut(self), bounds);
    lh_ui_object_set_class(lh_ui_button_get_object_mut(self), &lh_ui_button_class);
    lh_ui_object_change_style(lh_ui_button_get_object_mut(self), style);
    lh_ui_object_set_style_shadow_enabled(lh_ui_button_get_object_mut(self), lh_bool_true);
    lh_ui_object_set_focusable(lh_ui_button_get_object_mut(self), lh_bool_true);
    lh_ui_button_set_activate_callback(self, lh_null);
    lh_ui_button_set_context(self, lh_null);
    lh_ui_button_change_text(self, text, length);
}
