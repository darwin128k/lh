/** @file field.c @brief Fixed-capacity UTF-8 text entry widget. */

#include <lh/ui/code.h>

#include <lh/ui/text/field.h>
#include <lh/core/str/utf8.h>
#if defined(LH_UI_CODE_BANKED)
#    include "../object/region.h"
#endif

#if defined(LH_UI_CODE_BANKED)
#    define LH_UI_TEXT_FIELD_BANKED LH_UI_CODE_BANK_0_NOINLINE
#    define LH_UI_TEXT_FIELD_EDIT LH_UI_CODE_BANK_1_NOINLINE
#    define LH_UI_TEXT_FIELD_PAINT_BANKED LH_UI_CODE_BANK_2_NOINLINE
#    define LH_UI_TEXT_FIELD_FIXED LH_UI_CODE_NOINLINE
#    define LH_UI_TEXT_FIELD_DATA LH_UI_DATA_BANK_0
#else
#    define LH_UI_TEXT_FIELD_BANKED
#    define LH_UI_TEXT_FIELD_EDIT
#    define LH_UI_TEXT_FIELD_PAINT_BANKED
#    define LH_UI_TEXT_FIELD_FIXED
#    define LH_UI_TEXT_FIELD_DATA
#endif

static lh_bool_t
lh_ui_text_field_validate_printable_utf8(const char *text, lh_u16_t length)
{
    lh_u16_t offset = 0;
    while (offset < length)
    {
        lh_u32_t codepoint;
        lh_u32_t count;
        if (!lh_str_utf8_try_decode(text, length, offset, &codepoint, &count) ||
            codepoint < 0x20u || (codepoint >= 0x7Fu && codepoint <= 0x9Fu))
        {
            return lh_bool_false;
        }
        offset = (lh_u16_t)(offset + count);
    }
    return lh_bool_true;
}

static lh_u16_t
lh_ui_text_field_previous(const lh_ui_text_field_t *self, lh_u16_t offset)
{
    return (lh_u16_t)lh_str_utf8_get_prev_boundary(lh_ui_text_field_get_text(self), offset);
}

static lh_u16_t
lh_ui_text_field_next(const lh_ui_text_field_t *self, lh_u16_t offset)
{
    return (lh_u16_t)lh_str_utf8_get_next_boundary(lh_ui_text_field_get_text(self),
                                                   lh_ui_text_field_get_length(self), offset);
}

static void
lh_ui_text_field_remove(lh_ui_text_field_t *self, lh_u16_t start, lh_u16_t end)
{
    lh_u16_t length = lh_ui_text_field_get_length(self);
    char *buffer = lh_ui_text_field_get_buffer_mut(self);
    lh_u16_t source = end;
    lh_u16_t destination = start;
    while (source <= length)
    {
        buffer[destination++] = buffer[source++];
    }
    lh_ui_text_field_set_length(self, (lh_u16_t)(length - (end - start)));
    lh_ui_text_field_set_cursor(self, start);
    lh_ui_object_invalidate(lh_ui_text_field_get_object(self));
}

static lh_u16_t
lh_ui_text_field_visible_start(const lh_ui_text_field_t *self, lh_ui_painter_t *painter,
                               lh_u16_t font, lh_u16_t content_width, lh_u16_t caret_width)
{
    lh_u16_t prefix_width, line_height, offset, visible_width = 0;
    lh_u16_t available = content_width > caret_width ? (lh_u16_t)(content_width - caret_width) : 0;
    if (lh_ui_painter_try_measure_text(painter, lh_ui_text_field_get_text(self),
                                       lh_ui_text_field_get_cursor(self), font, &prefix_width,
                                       &line_height) &&
        prefix_width <= available)
    {
        return 0;
    }
    offset = lh_ui_text_field_get_cursor(self);
    while (offset > 0)
    {
        lh_u16_t previous = lh_ui_text_field_previous(self, offset);
        lh_u16_t glyph_width, glyph_height;
        if (!lh_ui_painter_try_measure_text(painter, lh_ui_text_field_get_text(self) + previous,
                                            (lh_u16_t)(offset - previous), font, &glyph_width,
                                            &glyph_height))
        {
            return offset;
        }
        if ((lh_u32_t)visible_width + glyph_width > available)
        {
            if (visible_width == 0)
            {
                offset = previous;
            }
            break;
        }
        visible_width = (lh_u16_t)(visible_width + glyph_width);
        offset = previous;
    }
    return offset;
}

LH_UI_TEXT_FIELD_BANKED static lh_bool_t
lh_ui_text_field_receive_scalar(lh_ui_object_t *object, lh_u32_t codepoint)
{
    (void)lh_ui_text_field_try_insert((lh_ui_text_field_t *)object, codepoint);
    return lh_bool_true;
}

LH_UI_TEXT_FIELD_BANKED static lh_bool_t
lh_ui_text_field_receive_action(lh_ui_object_t *object, lh_u8_t action)
{
    lh_ui_text_field_t *self = (lh_ui_text_field_t *)object;
    lh_u16_t cursor = lh_ui_text_field_get_cursor(self);
    lh_u16_t length = lh_ui_text_field_get_length(self);
    lh_u16_t previous, next;
    switch (action)
    {
    case LH_UI_TEXT_ACTION_BACKSPACE:
        if (cursor == 0)
        {
            return lh_bool_true;
        }
        previous = lh_ui_text_field_previous(self, cursor);
        lh_ui_text_field_remove(self, previous, cursor);
        return lh_bool_true;
    case LH_UI_TEXT_ACTION_DELETE:
        if (cursor >= length)
        {
            return lh_bool_true;
        }
        next = lh_ui_text_field_next(self, cursor);
        lh_ui_text_field_remove(self, cursor, next);
        return lh_bool_true;
    case LH_UI_TEXT_ACTION_LEFT:
        previous = lh_ui_text_field_previous(self, cursor);
        if (previous != cursor)
        {
            lh_ui_text_field_set_cursor(self, previous);
            lh_ui_object_invalidate(lh_ui_text_field_get_object(self));
        }
        return lh_bool_true;
    case LH_UI_TEXT_ACTION_RIGHT:
        next = lh_ui_text_field_next(self, cursor);
        if (next != cursor)
        {
            lh_ui_text_field_set_cursor(self, next);
            lh_ui_object_invalidate(lh_ui_text_field_get_object(self));
        }
        return lh_bool_true;
    case LH_UI_TEXT_ACTION_HOME:
        if (cursor != 0)
        {
            lh_ui_text_field_set_cursor(self, 0);
            lh_ui_object_invalidate(lh_ui_text_field_get_object(self));
        }
        return lh_bool_true;
    case LH_UI_TEXT_ACTION_END:
        if (cursor != length)
        {
            lh_ui_text_field_set_cursor(self, length);
            lh_ui_object_invalidate(lh_ui_text_field_get_object(self));
        }
        return lh_bool_true;
    default:
        return lh_bool_false;
    }
}

static const lh_ui_object_class_t lh_ui_text_field_class LH_UI_TEXT_FIELD_DATA = {
    lh_ui_text_field_paint,
    lh_null,
    lh_null,
    lh_null,
    lh_null,
    lh_null,
    lh_null,
    lh_null,
    lh_ui_text_field_receive_scalar,
    lh_ui_text_field_receive_action};

lh_ui_object_t *
lh_ui_text_field_get_object(lh_ui_text_field_t *self)
{
    return &self->object;
}

const lh_ui_object_t *
lh_ui_text_field_get_object_const(const lh_ui_text_field_t *self)
{
    return &self->object;
}

const char *
lh_ui_text_field_get_text(const lh_ui_text_field_t *self)
{
    return self->buffer;
}

char *
lh_ui_text_field_get_buffer_mut(lh_ui_text_field_t *self)
{
    return self->buffer;
}

void
lh_ui_text_field_set_buffer(lh_ui_text_field_t *self, char *buffer)
{
    self->buffer = buffer;
}

lh_u16_t
lh_ui_text_field_get_capacity(const lh_ui_text_field_t *self)
{
    return self->capacity;
}

void
lh_ui_text_field_set_capacity(lh_ui_text_field_t *self, lh_u16_t capacity)
{
    self->capacity = capacity;
}

lh_u16_t
lh_ui_text_field_get_length(const lh_ui_text_field_t *self)
{
    return self->length;
}

void
lh_ui_text_field_set_length(lh_ui_text_field_t *self, lh_u16_t length)
{
    self->length = length;
}

lh_u16_t
lh_ui_text_field_get_cursor(const lh_ui_text_field_t *self)
{
    return self->cursor;
}

void
lh_ui_text_field_set_cursor(lh_ui_text_field_t *self, lh_u16_t cursor)
{
    self->cursor = cursor;
}

LH_UI_TEXT_FIELD_BANKED lh_bool_t
lh_ui_text_field_try_init(lh_ui_text_field_t *self, const lh_ui_rect_t *bounds, char *buffer,
                          lh_u16_t capacity, const lh_ui_style_t *style)
{
    if (buffer == lh_null || capacity == 0)
    {
        return lh_bool_false;
    }
    lh_ui_object_init(lh_ui_text_field_get_object(self), bounds);
    lh_ui_object_set_class(lh_ui_text_field_get_object(self), &lh_ui_text_field_class);
    lh_ui_object_set_style(lh_ui_text_field_get_object(self), style);
    lh_ui_object_set_focusable(lh_ui_text_field_get_object(self), lh_bool_true);
    lh_ui_text_field_set_buffer(self, buffer);
    lh_ui_text_field_set_capacity(self, capacity);
    lh_ui_text_field_set_length(self, 0);
    lh_ui_text_field_set_cursor(self, 0);
    lh_ui_text_field_get_buffer_mut(self)[0] = '\0';
    return lh_bool_true;
}

LH_UI_TEXT_FIELD_FIXED lh_bool_t
lh_ui_text_field_try_set_text(lh_ui_text_field_t *self, const char *utf8, lh_u16_t length)
{
    char *buffer = lh_ui_text_field_get_buffer_mut(self);
    lh_u16_t current_length = lh_ui_text_field_get_length(self);
    lh_u16_t capacity = lh_ui_text_field_get_capacity(self);
    if ((utf8 == lh_null && length != 0) || length >= capacity ||
        !lh_ui_text_field_validate_printable_utf8(utf8, length))
    {
        return lh_bool_false;
    }
    lh_bool_t unchanged = current_length == length;
    for (lh_u16_t i = 0; i < length; ++i)
    {
        if (buffer[i] != utf8[i])
        {
            unchanged = lh_bool_false;
        }
    }
    if (unchanged && lh_ui_text_field_get_cursor(self) == length)
    {
        return lh_bool_true;
    }
    for (lh_u16_t i = 0; i < length; ++i)
    {
        buffer[i] = utf8[i];
    }
    buffer[length] = '\0';
    lh_ui_text_field_set_length(self, length);
    lh_ui_text_field_set_cursor(self, length);
    lh_ui_object_invalidate(lh_ui_text_field_get_object(self));
    return lh_bool_true;
}

#if defined(LH_UI_CODE_BANKED)
static struct
{
    lh_ui_text_field_t *self;
    lh_u32_t codepoint;
    lh_bool_t result;
} lh_ui_text_field_insert_call;

#    define LH_UI_TEXT_FIELD_INSERT_ATTRIBUTE LH_UI_TEXT_FIELD_EDIT
#    define LH_UI_TEXT_FIELD_INSERT_NAME lh_ui_text_field_try_insert_impl
#else
#    define LH_UI_TEXT_FIELD_INSERT_ATTRIBUTE LH_UI_TEXT_FIELD_BANKED
#    define LH_UI_TEXT_FIELD_INSERT_NAME lh_ui_text_field_try_insert
#endif
LH_UI_TEXT_FIELD_INSERT_ATTRIBUTE lh_bool_t
LH_UI_TEXT_FIELD_INSERT_NAME(lh_ui_text_field_t *self, lh_u32_t codepoint)
{
    char encoded[4];
    char *buffer = lh_ui_text_field_get_buffer_mut(self);
    lh_u16_t length = lh_ui_text_field_get_length(self);
    lh_u16_t cursor = lh_ui_text_field_get_cursor(self);
    lh_u8_t count;
    if (codepoint < 0x20u || (codepoint >= 0x7Fu && codepoint <= 0x9Fu) || codepoint > 0x10FFFFu ||
        (codepoint >= 0xD800u && codepoint <= 0xDFFFu))
    {
        return lh_bool_false;
    }
    count = (lh_u8_t)lh_str_utf8_encode(encoded, (lh_u32_t)sizeof encoded, codepoint);
    if ((lh_u32_t)length + count >= lh_ui_text_field_get_capacity(self))
    {
        return lh_bool_false;
    }
    lh_u16_t source = length;
    lh_u16_t destination = (lh_u16_t)(length + count);
    while (source >= cursor)
    {
        buffer[destination] = buffer[source];
        if (source == 0)
        {
            break;
        }
        --source;
        --destination;
    }
    for (lh_u8_t i = 0; i < count; ++i)
    {
        buffer[cursor + i] = encoded[i];
    }
    lh_ui_text_field_set_length(self, (lh_u16_t)(length + count));
    lh_ui_text_field_set_cursor(self, (lh_u16_t)(cursor + count));
#if defined(LH_UI_CODE_BANKED)
    lh_ui_object_invalidate_region_1(lh_ui_text_field_get_object(self));
#else
    lh_ui_object_invalidate(lh_ui_text_field_get_object(self));
#endif
    return lh_bool_true;
}

#if defined(LH_UI_CODE_BANKED)
LH_UI_TEXT_FIELD_EDIT static void
lh_ui_text_field_insert_invoke(void)
{
    lh_ui_text_field_insert_call.result = lh_ui_text_field_try_insert_impl(
        lh_ui_text_field_insert_call.self, lh_ui_text_field_insert_call.codepoint);
}

LH_UI_TEXT_FIELD_BANKED lh_bool_t
lh_ui_text_field_try_insert(lh_ui_text_field_t *self, lh_u32_t codepoint)
{
    lh_ui_text_field_insert_call.self = self;
    lh_ui_text_field_insert_call.codepoint = codepoint;
    LH_UI_CALL_CODE_BANK(1, lh_ui_text_field_insert_invoke);
    return lh_ui_text_field_insert_call.result;
}
#endif

LH_UI_TEXT_FIELD_FIXED lh_bool_t
lh_ui_text_field_try_set_cursor(lh_ui_text_field_t *self, lh_u16_t byte_offset)
{
    if (byte_offset > lh_ui_text_field_get_length(self) ||
        !lh_str_utf8_is_boundary(lh_ui_text_field_get_text(self), lh_ui_text_field_get_length(self),
                                 byte_offset))
    {
        return lh_bool_false;
    }
    if (lh_ui_text_field_get_cursor(self) == byte_offset)
    {
        return lh_bool_true;
    }
    lh_ui_text_field_set_cursor(self, byte_offset);
    lh_ui_object_invalidate(lh_ui_text_field_get_object(self));
    return lh_bool_true;
}

lh_bool_t
lh_ui_text_field_measure(lh_ui_text_field_t *self, lh_ui_painter_t *painter)
{
    const lh_ui_style_t *style = lh_ui_object_get_style(lh_ui_text_field_get_object(self));
    lh_u16_t width, height;
    lh_u8_t top, right, bottom, left;
    lh_u32_t measured_width, measured_height;
    if (style == lh_null ||
        !lh_ui_painter_try_measure_text(painter, lh_ui_text_field_get_text(self),
                                        lh_ui_text_field_get_length(self),
                                        lh_ui_style_get_font(style), &width, &height))
    {
        return lh_bool_false;
    }
    lh_ui_style_get_padding(style, &top, &right, &bottom, &left);
    measured_width = (lh_u32_t)width + left + right;
    measured_height = (lh_u32_t)height + top + bottom;
    if (measured_width < (lh_u32_t)height + left + right)
    {
        measured_width = (lh_u32_t)height + left + right;
    }
    if (measured_width > 65535u || measured_height > 65535u)
    {
        return lh_bool_false;
    }
    lh_ui_object_set_preferred_size(lh_ui_text_field_get_object(self), (lh_u16_t)measured_width,
                                    (lh_u16_t)measured_height);
    return lh_bool_true;
}

LH_UI_TEXT_FIELD_PAINT_BANKED void
lh_ui_text_field_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                       const lh_ui_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_text_field_t *self = (const lh_ui_text_field_t *)object;
    const lh_ui_style_t *style = lh_ui_object_get_style(object);
    lh_ui_style_state_t state;
    lh_ui_rect_t content, caret;
    lh_u8_t top, right, bottom, left;
    lh_u32_t foreground, background;
    lh_u16_t content_width, content_height, prefix_width = 0, line_height = 8;
    lh_u16_t caret_width = 8, visible_start = 0, font;
    lh_s32_t content_x, content_y, caret_x;
    if (style == lh_null)
    {
        return;
    }
    state = lh_ui_object_get_style_state(object, focused);
    lh_ui_style_get_colors(style, state, &foreground, &background);
    lh_ui_style_get_padding(style, &top, &right, &bottom, &left);
    font = lh_ui_style_get_font(style);
    if (focused &&
        !lh_ui_painter_try_measure_text(painter, "_", 1, font, &caret_width, &line_height))
    {
        caret_width = 8;
    }
    if (background != 0)
    {
        lh_ui_painter_fill_rect(painter, bounds, background);
    }
    content_width = lh_ui_rect_get_width(bounds) > (lh_u16_t)(left + right)
                        ? (lh_u16_t)(lh_ui_rect_get_width(bounds) - left - right)
                        : 0;
    content_height = lh_ui_rect_get_height(bounds) > (lh_u16_t)(top + bottom)
                         ? (lh_u16_t)(lh_ui_rect_get_height(bounds) - top - bottom)
                         : 0;
    content_x = (lh_s32_t)lh_ui_rect_get_x(bounds) + left;
    content_y = (lh_s32_t)lh_ui_rect_get_y(bounds) + top;
    if (content_x > 32767L)
    {
        content_x = 32767L;
    }
    if (content_x < -32768L)
    {
        content_x = -32768L;
    }
    if (content_y > 32767L)
    {
        content_y = 32767L;
    }
    if (content_y < -32768L)
    {
        content_y = -32768L;
    }
    lh_ui_rect_set(&content, (lh_s16_t)content_x, (lh_s16_t)content_y, content_width,
                   content_height);
    if (focused)
    {
        visible_start =
            lh_ui_text_field_visible_start(self, painter, font, content_width, caret_width);
    }
    lh_ui_painter_draw_text(painter, &content, lh_ui_text_field_get_text(self) + visible_start,
                            (lh_u16_t)(lh_ui_text_field_get_length(self) - visible_start), font,
                            foreground, LH_UI_TEXT_ALIGN_LEFT);
    if (!focused)
    {
        return;
    }
    if (lh_ui_painter_try_measure_text(
            painter, lh_ui_text_field_get_text(self) + visible_start,
            (lh_u16_t)(lh_ui_text_field_get_cursor(self) - visible_start), font, &prefix_width,
            &line_height))
    {
        caret_x = content_x + prefix_width;
    }
    else
    {
        caret_x = content_x;
    }
    if (caret_x < -32768L || caret_x > 32767L || caret_x >= content_x + content_width ||
        content_height == 0)
    {
        return;
    }
    lh_ui_rect_set(&caret, (lh_s16_t)caret_x, (lh_s16_t)content_y,
                   (lh_u16_t)(content_x + content_width - caret_x), content_height);
    lh_ui_painter_draw_text(painter, &caret, "_", 1, font, foreground, LH_UI_TEXT_ALIGN_LEFT);
}
