/** @file button.c @brief Focusable button widget. */

#include <lh/ui/code.h>

#include <lh/ui/button.h>

#include <lh/ui/painter.h>
#if defined(LH_UI_CODE_BANKED)
typedef struct lh_ui_button_paint_call
{
    const lh_ui_object_t *object;
    lh_ui_painter_t *painter;
    const lh_ui_rect_t *bounds;
    lh_bool_t focused;
} lh_ui_button_paint_call_t;

static lh_ui_button_paint_call_t lh_ui_button_paint_call;
static void lh_ui_button_paint_banked(void);
#endif

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_3_NOINLINE
static void
lh_ui_button_paint_impl(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                        const lh_ui_rect_t *bounds, lh_bool_t focused)
#else
void
lh_ui_button_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                   const lh_ui_rect_t *bounds, lh_bool_t focused)
#endif
{
    const lh_ui_button_t *self = (const lh_ui_button_t *)object;
    const lh_ui_style_t *style = lh_ui_object_get_style(object);
    lh_ui_style_state_t state = lh_ui_object_get_style_state(object, focused);
    lh_ui_rect_t content;
    lh_s32_t x;
    lh_s32_t y;
    lh_u16_t horizontal, vertical;
    lh_u8_t padding_top, padding_right, padding_bottom, padding_left;
    lh_s8_t shadow_x, shadow_y;
    lh_u32_t foreground, background;
    lh_u32_t shadow_color;
    lh_u8_t border_width;
    lh_u32_t border_color;

    if (style == lh_null)
    {
        return;
    }
    lh_ui_style_get_colors(style, state, &foreground, &background);
    lh_ui_style_get_padding(style, &padding_top, &padding_right, &padding_bottom, &padding_left);
    lh_ui_style_get_shadow(style, &shadow_x, &shadow_y, &shadow_color);
    lh_ui_style_get_border(style, &border_width, &border_color);
    lh_ui_painter_draw_shadow(painter, bounds, shadow_x, shadow_y, shadow_color);
    x = (lh_s32_t)lh_ui_rect_get_x(bounds) + padding_left;
    y = (lh_s32_t)lh_ui_rect_get_y(bounds) + padding_top;
    if (background != 0)
    {
        if (border_width == 0 || (border_color & 0xFFu) == 0)
        {
            lh_ui_painter_fill_rect(painter, bounds, background);
        }
    }
    if (border_width != 0 && (border_color & 0xFFu) != 0)
    {
        lh_u16_t width = lh_ui_rect_get_width(bounds);
        lh_u16_t height = lh_ui_rect_get_height(bounds);
        lh_u16_t edge_x = width < border_width ? width : border_width;
        lh_u16_t edge_y = height < border_width ? height : border_width;
        lh_u16_t inner_width = width > edge_x * 2u ? (lh_u16_t)(width - edge_x * 2u) : 0;
        lh_u16_t inner_height = height > edge_y * 2u ? (lh_u16_t)(height - edge_y * 2u) : 0;
        lh_s16_t left = lh_ui_rect_get_x(bounds);
        lh_s16_t top = lh_ui_rect_get_y(bounds);
        lh_ui_rect_t edge;

        lh_ui_rect_set(&edge, left, top, width, edge_y);
        lh_ui_painter_fill_rect(painter, &edge, border_color);
        lh_ui_rect_set(&edge, left, (lh_s16_t)(top + height - edge_y), width, edge_y);
        lh_ui_painter_fill_rect(painter, &edge, border_color);
        lh_ui_rect_set(&edge, left, (lh_s16_t)(top + edge_y), edge_x, inner_height);
        lh_ui_painter_fill_rect(painter, &edge, border_color);
        lh_ui_rect_set(&edge, (lh_s16_t)(left + width - edge_x), (lh_s16_t)(top + edge_y), edge_x,
                       inner_height);
        lh_ui_painter_fill_rect(painter, &edge, border_color);
        if (background != 0)
        {
            lh_ui_rect_set(&content, (lh_s16_t)(left + edge_x), (lh_s16_t)(top + edge_y),
                           inner_width, inner_height);
            lh_ui_painter_fill_rect(painter, &content, background);
        }
    }

    horizontal = (lh_u16_t)padding_left + padding_right;
    vertical = (lh_u16_t)padding_top + padding_bottom;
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
    lh_ui_painter_draw_text(painter, &content, lh_ui_button_get_text(self),
                            lh_ui_button_get_length(self), lh_ui_style_get_font(style), foreground,
                            lh_ui_style_get_align(style));
}

#if defined(LH_UI_CODE_BANKED)
static void
lh_ui_button_paint_banked(void)
{
    lh_ui_button_paint_impl(lh_ui_button_paint_call.object, lh_ui_button_paint_call.painter,
                            lh_ui_button_paint_call.bounds, lh_ui_button_paint_call.focused);
}

void
lh_ui_button_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                   const lh_ui_rect_t *bounds, lh_bool_t focused)
{
    lh_ui_button_paint_call.object = object;
    lh_ui_button_paint_call.painter = painter;
    lh_ui_button_paint_call.bounds = bounds;
    lh_ui_button_paint_call.focused = focused;
    LH_UI_CALL_CODE_BANK(3, lh_ui_button_paint_banked);
}
#endif

void
lh_ui_button_activate_object(lh_ui_object_t *object)
{
    lh_ui_button_t *self = (lh_ui_button_t *)object;
    if (lh_ui_button_get_activate_callback(self) != lh_null && lh_ui_object_is_enabled(object))
    {
        lh_ui_button_get_activate_callback(self)(lh_ui_button_get_context_mut(self), self);
    }
}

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
lh_ui_button_get_object(lh_ui_button_t *self)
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
lh_ui_button_init(lh_ui_button_t *self, const lh_ui_rect_t *bounds, const char *text,
                  lh_u16_t length, const lh_ui_style_t *style)
{
    lh_ui_object_init(lh_ui_button_get_object(self), bounds);
    lh_ui_object_set_class(lh_ui_button_get_object(self), &lh_ui_button_class);
    lh_ui_object_set_style(lh_ui_button_get_object(self), style);
    lh_ui_object_set_style_shadow_enabled(lh_ui_button_get_object(self), lh_bool_true);
    lh_ui_object_set_focusable(lh_ui_button_get_object(self), lh_bool_true);
    lh_ui_button_set_activate_callback(self, lh_null);
    lh_ui_button_set_context(self, lh_null);
    lh_ui_button_set_text(self, text, length);
}

void
lh_ui_button_set_text(lh_ui_button_t *self, const char *text, lh_u16_t length)
{
    if (lh_ui_button_get_text(self) == text && lh_ui_button_get_length(self) == length)
    {
        return;
    }
    lh_ui_button_set_label_text(self, text);
    lh_ui_button_set_length(self, length);
    lh_ui_object_invalidate(lh_ui_button_get_object(self));
}

void
lh_ui_button_set_activate(lh_ui_button_t *self, lh_ui_button_activate_cb callback, void *context)
{
    lh_ui_button_set_activate_callback(self, callback);
    lh_ui_button_set_context(self, context);
}
