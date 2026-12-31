/**
 * @file textbox.c
 * @brief An OS-free single-line text input widget.
 */

#include <lh/ui/textbox.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/memory/std.h>
#include <lh/core/str/utf8.h>
#include <lh/ui/label.h>

const lh_math_rect_t *
lh_ui_textbox_get_rect(const lh_ui_textbox_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->rect);
}

lh_void
lh_ui_textbox_set_rect(lh_ui_textbox_t *self, const lh_math_rect_t *rect)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(rect);
    self->rect = *rect;
}

lh_char_t *
lh_ui_textbox_get_buffer(const lh_ui_textbox_t *self)
{
    lh_assert_runtime_ref(self);
    return self->buffer;
}

lh_usize_t
lh_ui_textbox_get_capacity(const lh_ui_textbox_t *self)
{
    lh_assert_runtime_ref(self);
    return self->capacity;
}

lh_usize_t
lh_ui_textbox_get_length(const lh_ui_textbox_t *self)
{
    lh_assert_runtime_ref(self);
    return self->length;
}

lh_usize_t
lh_ui_textbox_get_cursor(const lh_ui_textbox_t *self)
{
    lh_assert_runtime_ref(self);
    return self->cursor;
}

lh_void
lh_ui_textbox_set_cursor(lh_ui_textbox_t *self, lh_usize_t cursor)
{
    lh_assert_runtime_ref(self);
    const lh_usize_t length = lh_ui_textbox_get_length(self);
    self->cursor = lh_math_min(cursor, length);
}

lh_str_view_t
lh_ui_textbox_get_text(const lh_ui_textbox_t *self)
{
    lh_str_view_t view;
    lh_str_view_init_by_size(lh_addr_of(view), lh_ui_textbox_get_buffer(self),
                             lh_ui_textbox_get_length(self));
    return view;
}

const lh_font_t *
lh_ui_textbox_get_font(const lh_ui_textbox_t *self)
{
    lh_assert_runtime_ref(self);
    return self->font;
}

lh_void
lh_ui_textbox_set_font(lh_ui_textbox_t *self, const lh_font_t *font)
{
    lh_assert_runtime_ref(self);
    self->font = font;
}

lh_bool_t
lh_ui_textbox_is_active(const lh_ui_textbox_t *self)
{
    lh_assert_runtime_ref(self);
    return self->active;
}

lh_void
lh_ui_textbox_set_active(lh_ui_textbox_t *self, lh_bool_t active)
{
    lh_assert_runtime_ref(self);
    self->active = active;
}

lh_math_scalar_t
lh_ui_textbox_get_padding(const lh_ui_textbox_t *self)
{
    lh_assert_runtime_ref(self);
    return self->padding;
}

lh_void
lh_ui_textbox_set_padding(lh_ui_textbox_t *self, lh_math_scalar_t padding)
{
    lh_assert_runtime_ref(self);
    self->padding = lh_math_max(0, padding);
}

lh_math_scalar_t
lh_ui_textbox_get_scroll_x(const lh_ui_textbox_t *self)
{
    lh_assert_runtime_ref(self);
    return self->scroll_x;
}

lh_void
lh_ui_textbox_set_scroll_x(lh_ui_textbox_t *self, lh_math_scalar_t scroll_x)
{
    lh_assert_runtime_ref(self);
    self->scroll_x = lh_math_max(0, scroll_x);
}

lh_void
lh_ui_textbox_sync_scroll(lh_ui_textbox_t *self)
{
    const lh_font_t *font = lh_ui_textbox_get_font(self);
    if (lh_ptr_is_null(font))
    {
        lh_ui_textbox_set_scroll_x(self, 0);
        return;
    }
    const lh_math_rect_t *rect = lh_ui_textbox_get_rect(self);
    const lh_math_scalar_t view_w =
        lh_math_max(1, lh_math_rect_get_width(rect) - lh_ui_textbox_get_padding(self) * 2 - 1);

    lh_math_scalar_t caret_x = 0;
    const lh_usize_t cur = lh_ui_textbox_get_cursor(self);
    if (cur > 0U)
    {
        lh_str_view_t prefix;
        lh_str_view_init_by_size(lh_addr_of(prefix), lh_ui_textbox_get_buffer(self), cur);
        lh_math_size_t desired;
        lh_font_measure_text(font, prefix, lh_addr_of(desired));
        caret_x = lh_math_size_get_width(lh_addr_of(desired));
    }

    lh_math_scalar_t sx = lh_ui_textbox_get_scroll_x(self);
    if (caret_x < sx)
    {
        sx = caret_x;
    }
    else if (caret_x > sx + view_w)
    {
        sx = caret_x - view_w;
    }
    lh_ui_textbox_set_scroll_x(self, sx);
}

lh_void
lh_ui_textbox_set_colors(lh_ui_textbox_t *self, lh_u32_t bg_color, lh_u32_t border_color,
                         lh_u32_t focus_color, lh_u32_t text_color, lh_u32_t cursor_color)
{
    lh_assert_runtime_ref(self);
    self->bg_color = bg_color;
    self->border_color = border_color;
    self->focus_color = focus_color;
    self->text_color = text_color;
    self->cursor_color = cursor_color;
}

lh_void
lh_ui_textbox_set_on_change(lh_ui_textbox_t *self, lh_ui_textbox_change_fn_ptr fn, lh_ptr context)
{
    lh_assert_runtime_ref(self);
    self->change_fn = fn;
    self->change_context = context;
}

lh_void
lh_ui_textbox_set_on_submit(lh_ui_textbox_t *self, lh_ui_textbox_submit_fn_ptr fn, lh_ptr context)
{
    lh_assert_runtime_ref(self);
    self->submit_fn = fn;
    self->submit_context = context;
}

lh_void
lh_ui_textbox_init(lh_ui_textbox_t *self, const lh_math_rect_t *rect, lh_char_t *buffer,
                   lh_usize_t capacity, lh_usize_t initial_length, const lh_font_t *font)
{
    lh_assert_runtime_ref(self);
    lh_ui_textbox_set_rect(self, rect);
    self->buffer = buffer;
    self->capacity = capacity;
    self->length = lh_math_min(initial_length, capacity);
    self->cursor = self->length;
    lh_ui_textbox_set_font(self, font);
    lh_ui_textbox_set_active(self, lh_bool_false);
    lh_ui_textbox_set_colors(self, 0x16202AFFU, 0x4A5B6DFFU, 0x7AB8FFFFU, 0xF0F4F8FFU, 0xF0F4F8FFU);
    lh_ui_textbox_set_padding(self, 4);
    lh_ui_textbox_set_scroll_x(self, 0);
    lh_ui_textbox_set_on_change(self, lh_null, lh_null);
    lh_ui_textbox_set_on_submit(self, lh_null, lh_null);
}

lh_void
lh_ui_textbox_paint(const lh_ui_textbox_t *self, lh_draw_canvas_t *canvas)
{
    const lh_math_rect_t *rect = lh_ui_textbox_get_rect(self);
    lh_draw_canvas_fill_rect(canvas, rect, self->bg_color);

    const lh_bool_t active = lh_ui_textbox_is_active(self);
    lh_draw_canvas_border(canvas, rect, active ? 2U : 1U,
                          active ? self->focus_color : self->border_color);

    const lh_math_scalar_t pad = lh_ui_textbox_get_padding(self);
    const lh_math_scalar_t inner_w = lh_math_max(0, lh_math_rect_get_width(rect) - pad * 2);
    const lh_math_scalar_t inner_h = lh_math_max(0, lh_math_rect_get_height(rect) - pad * 2);
    if (inner_w <= 0 || inner_h <= 0)
    {
        return;
    }

    lh_math_rect_t inner;
    lh_math_rect_init(lh_addr_of(inner), lh_math_rect_get_x(rect) + pad,
                      lh_math_rect_get_y(rect) + pad, inner_w, inner_h);
    lh_draw_canvas_clip(canvas, lh_addr_of(inner));

    const lh_font_t *font = lh_ui_textbox_get_font(self);
    const lh_usize_t length = lh_ui_textbox_get_length(self);
    const lh_math_scalar_t sx = lh_ui_textbox_get_scroll_x(self);
    if (lh_null_ne(font) && length > 0U)
    {
        lh_math_rect_t text_rect;
        lh_math_rect_init(lh_addr_of(text_rect), lh_math_rect_get_x(lh_addr_of(inner)) - sx,
                          lh_math_rect_get_y(lh_addr_of(inner)), inner_w + sx, inner_h);
        lh_ui_label_t label;
        lh_ui_label_init(lh_addr_of(label), lh_addr_of(text_rect), font,
                         lh_ui_textbox_get_text(self), self->text_color);
        lh_ui_label_set_align(lh_addr_of(label), lh_ui_align_start, lh_ui_align_center);
        lh_ui_label_paint(lh_addr_of(label), canvas);
    }

    if (active)
    {
        lh_math_scalar_t cursor_x = lh_math_rect_get_x(lh_addr_of(inner)) - sx;
        const lh_usize_t cursor = lh_ui_textbox_get_cursor(self);
        if (lh_null_ne(font) && cursor > 0U)
        {
            lh_str_view_t prefix;
            lh_str_view_init_by_size(lh_addr_of(prefix), lh_ui_textbox_get_buffer(self), cursor);
            lh_math_size_t desired;
            lh_font_measure_text(font, prefix, lh_addr_of(desired));
            cursor_x += lh_math_size_get_width(lh_addr_of(desired));
        }

        const lh_math_scalar_t cursor_h =
            lh_null_ne(font) ? lh_math_min(inner_h, lh_cast_static(lh_math_scalar_t,
                                                                   lh_font_get_line_height(font)))
                             : inner_h;
        const lh_math_scalar_t caret_h = lh_math_max(1, cursor_h);
        lh_math_rect_t caret;
        lh_math_rect_init(lh_addr_of(caret), cursor_x,
                          lh_math_rect_get_y(lh_addr_of(inner)) + (inner_h - caret_h) / 2, 1,
                          caret_h);
        lh_draw_canvas_fill_rect(canvas, lh_addr_of(caret), self->cursor_color);
    }

    lh_draw_canvas_unclip(canvas);
}

lh_bool_t
lh_ui_textbox_try_handle(lh_ui_textbox_t *self, const lh_input_event_t *event)
{
    lh_assert_runtime_ref(event);
    const lh_input_kind_t kind = lh_input_event_get_kind(event);

    if (kind == lh_input_kind_click || kind == lh_input_kind_pointer_down)
    {
        lh_math_point_t point;
        lh_math_point_init(lh_addr_of(point), lh_input_coord_to_int(lh_input_event_get_x(event)),
                           lh_input_coord_to_int(lh_input_event_get_y(event)));
        const lh_bool_t inside = lh_math_rect_contains_point(lh_ui_textbox_get_rect(self), point);
        if (!inside || lh_ui_textbox_is_active(self))
        {
            return lh_bool_false;
        }
        lh_ui_textbox_set_active(self, lh_bool_true);
        return lh_bool_true;
    }

    if (!lh_ui_textbox_is_active(self))
    {
        return lh_bool_false;
    }

    lh_char_t *buf = lh_ui_textbox_get_buffer(self);
    const lh_usize_t cap = lh_ui_textbox_get_capacity(self);
    const lh_usize_t len = lh_ui_textbox_get_length(self);
    const lh_usize_t cur = lh_ui_textbox_get_cursor(self);

    if (kind == lh_input_kind_text)
    {
        const lh_u32_t code = lh_input_event_get_code(event);
        if (lh_ptr_is_null(buf) || code < 0x20U || code == 0x7FU)
        {
            return lh_bool_false;
        }
        const lh_u32_t bytes = lh_str_utf8_get_encoded_size(code);
        if (bytes == 0U || len + bytes > cap)
        {
            return lh_bool_false;
        }
        if (cur < len)
        {
            lh_memory_std_move(buf + cur + bytes, buf + cur, len - cur);
        }
        lh_str_utf8_encode(buf + cur, bytes, code);
        self->length = len + bytes;
        self->cursor = cur + bytes;
        lh_ui_textbox_sync_scroll(self);
        if (lh_null_ne(lh_ptr_rcast(lh_void, self->change_fn)))
        {
            self->change_fn(self, lh_ui_textbox_get_text(self), self->change_context);
        }
        return lh_bool_true;
    }

    if (kind != lh_input_kind_key_down)
    {
        return lh_bool_false;
    }

    const lh_key_t key = lh_input_event_get_key(event);
    if (key == lh_key_backspace)
    {
        if (cur == 0U || lh_ptr_is_null(buf))
        {
            return lh_bool_false;
        }
        const lh_usize_t prev_cur = lh_str_utf8_get_prev_boundary(buf, cur);
        const lh_usize_t del_bytes = cur - prev_cur;
        if (cur < len)
        {
            lh_memory_std_move(buf + prev_cur, buf + cur, len - cur);
        }
        self->length = len - del_bytes;
        self->cursor = prev_cur;
        lh_ui_textbox_sync_scroll(self);
        if (lh_null_ne(lh_ptr_rcast(lh_void, self->change_fn)))
        {
            self->change_fn(self, lh_ui_textbox_get_text(self), self->change_context);
        }
        return lh_bool_true;
    }

    if (key == lh_key_delete)
    {
        if (cur >= len || lh_ptr_is_null(buf))
        {
            return lh_bool_false;
        }
        const lh_usize_t next_cur = lh_str_utf8_get_next_boundary(buf, len, cur);
        const lh_usize_t del_bytes = next_cur - cur;
        if (next_cur < len)
        {
            lh_memory_std_move(buf + cur, buf + next_cur, len - next_cur);
        }
        self->length = len - del_bytes;
        lh_ui_textbox_sync_scroll(self);
        if (lh_null_ne(lh_ptr_rcast(lh_void, self->change_fn)))
        {
            self->change_fn(self, lh_ui_textbox_get_text(self), self->change_context);
        }
        return lh_bool_true;
    }

    if (key == lh_key_left)
    {
        if (cur == 0U)
        {
            return lh_bool_false;
        }
        lh_ui_textbox_set_cursor(self, lh_str_utf8_get_prev_boundary(buf, cur));
        lh_ui_textbox_sync_scroll(self);
        return lh_bool_true;
    }

    if (key == lh_key_right)
    {
        if (cur >= len)
        {
            return lh_bool_false;
        }
        lh_ui_textbox_set_cursor(self, lh_str_utf8_get_next_boundary(buf, len, cur));
        lh_ui_textbox_sync_scroll(self);
        return lh_bool_true;
    }

    if (key == lh_key_home)
    {
        if (cur == 0U)
        {
            return lh_bool_false;
        }
        lh_ui_textbox_set_cursor(self, 0U);
        lh_ui_textbox_sync_scroll(self);
        return lh_bool_true;
    }

    if (key == lh_key_end)
    {
        if (cur >= len)
        {
            return lh_bool_false;
        }
        lh_ui_textbox_set_cursor(self, len);
        lh_ui_textbox_sync_scroll(self);
        return lh_bool_true;
    }

    if (key == lh_key_enter)
    {
        if (lh_null_ne(lh_ptr_rcast(lh_void, self->submit_fn)))
        {
            self->submit_fn(self, lh_ui_textbox_get_text(self), self->submit_context);
        }
        return lh_bool_false;
    }

    return lh_bool_false;
}

const lh_math_rect_t *
lh_ui_textbox_widget_get_rect(const lh_ptr instance)
{
    return lh_ui_textbox_get_rect(lh_cast_static(const lh_ui_textbox_t *, instance));
}

lh_void
lh_ui_textbox_widget_arrange(lh_ptr instance, const lh_math_rect_t *rect)
{
    lh_ui_textbox_set_rect(lh_cast_static(lh_ui_textbox_t *, instance), rect);
}

lh_void
lh_ui_textbox_widget_paint(const lh_ptr instance, lh_draw_canvas_t *canvas)
{
    lh_ui_textbox_paint(lh_cast_static(const lh_ui_textbox_t *, instance), canvas);
}

lh_bool_t
lh_ui_textbox_widget_try_handle(lh_ptr instance, const lh_input_event_t *event)
{
    return lh_ui_textbox_try_handle(lh_cast_static(lh_ui_textbox_t *, instance), event);
}

lh_void
lh_ui_textbox_widget_set_active(lh_ptr instance, lh_bool_t active)
{
    lh_ui_textbox_set_active(lh_cast_static(lh_ui_textbox_t *, instance), active);
}

static const lh_ui_widget_api_t lh_ui_textbox_widget_api = {
    lh_ui_textbox_widget_get_rect,   lh_null,
    lh_ui_textbox_widget_arrange,    lh_ui_textbox_widget_paint,
    lh_ui_textbox_widget_try_handle, lh_ui_textbox_widget_set_active};

const lh_ui_widget_api_t *
lh_ui_textbox_get_widget_api(void)
{
    return lh_addr_of(lh_ui_textbox_widget_api);
}
