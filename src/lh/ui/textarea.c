/**
 * @file textarea.c
 * @brief An OS-free multi-line text editor widget.
 */

#include <lh/ui/textarea.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/char/map.h>
#include <lh/core/memory/std.h>
#include <lh/core/str/utf8.h>
#include <lh/core/util/return.h>
#include <lh/ui/label.h>

const lh_math_rect_t *
lh_ui_textarea_get_rect(const lh_ui_textarea_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->rect);
}

lh_void
lh_ui_textarea_set_rect(lh_ui_textarea_t *self, const lh_math_rect_t *rect)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(rect);
    self->rect = *rect;
}

lh_char_t *
lh_ui_textarea_get_buffer(const lh_ui_textarea_t *self)
{
    lh_assert_runtime_ref(self);
    return self->buffer;
}

lh_usize_t
lh_ui_textarea_get_capacity(const lh_ui_textarea_t *self)
{
    lh_assert_runtime_ref(self);
    return self->capacity;
}

lh_usize_t
lh_ui_textarea_get_length(const lh_ui_textarea_t *self)
{
    lh_assert_runtime_ref(self);
    return self->length;
}

lh_usize_t
lh_ui_textarea_get_cursor(const lh_ui_textarea_t *self)
{
    lh_assert_runtime_ref(self);
    return self->cursor;
}

lh_usize_t
lh_ui_textarea_get_selection_anchor(const lh_ui_textarea_t *self)
{
    lh_assert_runtime_ref(self);
    return self->selection_anchor;
}

lh_void
lh_ui_textarea_set_selection(lh_ui_textarea_t *self, lh_usize_t anchor, lh_usize_t cursor)
{
    lh_assert_runtime_ref(self);

    const lh_usize_t length = lh_ui_textarea_get_length(self);

    self->selection_anchor = lh_math_min(anchor, length);
    self->cursor = lh_math_min(cursor, length);
}

lh_void
lh_ui_textarea_set_cursor(lh_ui_textarea_t *self, lh_usize_t cursor)
{
    lh_ui_textarea_set_selection(self, cursor, cursor);
}

lh_bool_t
lh_ui_textarea_has_selection(const lh_ui_textarea_t *self)
{
    return lh_ui_textarea_get_selection_anchor(self) != lh_ui_textarea_get_cursor(self)
               ? lh_bool_true
               : lh_bool_false;
}

lh_str_view_t
lh_ui_textarea_get_text(const lh_ui_textarea_t *self)
{
    lh_str_view_t view;

    lh_str_view_init_by_size(lh_addr_of(view), lh_ui_textarea_get_buffer(self),
                             lh_ui_textarea_get_length(self));
    return view;
}

lh_str_view_t
lh_ui_textarea_get_selected_text(const lh_ui_textarea_t *self)
{
    const lh_usize_t a = lh_ui_textarea_get_selection_anchor(self);
    const lh_usize_t b = lh_ui_textarea_get_cursor(self);
    const lh_usize_t start = lh_math_min(a, b);
    const lh_usize_t end = lh_math_max(a, b);
    lh_str_view_t view;

    if (start == end || lh_ptr_is_null(lh_ui_textarea_get_buffer(self)))
    {
        lh_str_view_init_empty(lh_addr_of(view));
        return view;
    }
    lh_str_view_init_by_size(lh_addr_of(view), lh_ui_textarea_get_buffer(self) + start,
                             end - start);
    return view;
}

const lh_font_t *
lh_ui_textarea_get_font(const lh_ui_textarea_t *self)
{
    lh_assert_runtime_ref(self);
    return self->font;
}

lh_void
lh_ui_textarea_set_font(lh_ui_textarea_t *self, const lh_font_t *font)
{
    lh_assert_runtime_ref(self);
    self->font = font;
}

const lh_os_clipboard_t *
lh_ui_textarea_get_clipboard(const lh_ui_textarea_t *self)
{
    lh_assert_runtime_ref(self);
    return self->clipboard;
}

lh_void
lh_ui_textarea_set_clipboard(lh_ui_textarea_t *self, const lh_os_clipboard_t *clipboard)
{
    lh_assert_runtime_ref(self);
    self->clipboard = clipboard;
}

lh_bool_t
lh_ui_textarea_is_active(const lh_ui_textarea_t *self)
{
    lh_assert_runtime_ref(self);
    return self->active;
}

lh_void
lh_ui_textarea_set_active(lh_ui_textarea_t *self, lh_bool_t active)
{
    lh_assert_runtime_ref(self);
    self->active = active;
    if (!active)
    {
        self->dragging = lh_bool_false;
    }
}

lh_math_scalar_t
lh_ui_textarea_get_padding(const lh_ui_textarea_t *self)
{
    lh_assert_runtime_ref(self);
    return self->padding;
}

lh_void
lh_ui_textarea_set_padding(lh_ui_textarea_t *self, lh_math_scalar_t padding)
{
    lh_assert_runtime_ref(self);
    self->padding = lh_math_max(0, padding);
}

lh_math_scalar_t
lh_ui_textarea_get_scroll_y(const lh_ui_textarea_t *self)
{
    lh_assert_runtime_ref(self);
    return self->scroll_y;
}

lh_void
lh_ui_textarea_set_scroll_y(lh_ui_textarea_t *self, lh_math_scalar_t scroll_y)
{
    lh_assert_runtime_ref(self);
    self->scroll_y = lh_math_max(0, scroll_y);
}

lh_void
lh_ui_textarea_set_colors(lh_ui_textarea_t *self, lh_u32_t bg_color, lh_u32_t border_color,
                          lh_u32_t focus_color, lh_u32_t text_color, lh_u32_t cursor_color,
                          lh_u32_t selection_color)
{
    lh_assert_runtime_ref(self);
    self->bg_color = bg_color;
    self->border_color = border_color;
    self->focus_color = focus_color;
    self->text_color = text_color;
    self->cursor_color = cursor_color;
    self->selection_color = selection_color;
}

lh_void
lh_ui_textarea_set_on_change(lh_ui_textarea_t *self, lh_ui_textarea_change_fn_ptr fn,
                             lh_ptr context)
{
    lh_assert_runtime_ref(self);
    self->change_fn = fn;
    self->change_context = context;
}

lh_void
lh_ui_textarea_init(lh_ui_textarea_t *self, const lh_math_rect_t *rect, lh_char_t *buffer,
                    lh_usize_t capacity, lh_usize_t initial_length, const lh_font_t *font)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(rect);
    self->rect = *rect;
    self->buffer = buffer;
    self->capacity = capacity;
    self->length = lh_math_min(initial_length, capacity);
    self->cursor = self->length;
    self->selection_anchor = self->length;
    self->font = font;
    self->clipboard = lh_null;
    self->active = lh_bool_false;
    self->dragging = lh_bool_false;
    self->bg_color = 0x1A222BFFU;
    self->border_color = 0x455364FFU;
    self->focus_color = 0x4A90D9FFU;
    self->text_color = 0xE8EEF5FFU;
    self->cursor_color = 0xFFFFFFFFU;
    self->selection_color = 0x2B5788FFU;
    self->padding = 6;
    self->scroll_y = 0;
    self->wheel_step = 24;
    self->change_fn = lh_null;
    self->change_context = lh_null;
}

lh_void
lh_ui_textarea_inner_rect(const lh_ui_textarea_t *self, lh_math_rect_t *out_inner)
{
    const lh_math_rect_t *rect = lh_ui_textarea_get_rect(self);
    const lh_math_scalar_t pad = lh_ui_textarea_get_padding(self);
    const lh_math_scalar_t w = lh_math_max(1, lh_math_rect_get_width(rect) - pad * 2);
    const lh_math_scalar_t h = lh_math_max(1, lh_math_rect_get_height(rect) - pad * 2);

    lh_math_rect_init(out_inner, lh_math_rect_get_x(rect) + pad, lh_math_rect_get_y(rect) + pad, w,
                      h);
}

lh_math_scalar_t
lh_ui_textarea_get_line_height(const lh_ui_textarea_t *self)
{
    const lh_font_t *font = lh_ui_textarea_get_font(self);

    if (lh_ptr_is_null(font))
    {
        return 16;
    }
    return lh_math_max(1, lh_cast_static(lh_math_scalar_t, lh_font_get_line_height(font)));
}

lh_math_scalar_t
lh_ui_textarea_measure_content_height(const lh_ui_textarea_t *self)
{
    const lh_font_t *font = lh_ui_textarea_get_font(self);
    const lh_math_scalar_t lh = lh_ui_textarea_get_line_height(self);

    if (lh_ptr_is_null(font))
    {
        return lh;
    }

    lh_math_rect_t inner;

    lh_ui_textarea_inner_rect(self, lh_addr_of(inner));

    const lh_str_view_t text = lh_ui_textarea_get_text(self);
    const lh_usize_t length = lh_str_view_get_size(lh_addr_of(text));
    const lh_math_scalar_t max_w = lh_math_max(1, lh_math_rect_get_width(lh_addr_of(inner)) - 2);
    lh_usize_t offset = 0U;
    lh_math_scalar_t lines = 0;

    while (offset < length)
    {
        lh_usize_t line_end = 0U;
        lh_usize_t next = 0U;

        if (!lh_font_wrap_next(font, text, offset, max_w, lh_addr_of(line_end), lh_addr_of(next),
                               lh_null))
        {
            break;
        }
        ++lines;
        offset = next;
    }

    const lh_char_t *buf = lh_ui_textarea_get_buffer(self);

    if (lines == 0 || (length > 0U && lh_null_ne(buf) && buf[length - 1U] == lh_char_map_lf))
    {
        ++lines;
    }
    return lines * lh;
}

lh_void
lh_ui_textarea_clamp_scroll(lh_ui_textarea_t *self)
{
    lh_math_rect_t inner;

    lh_ui_textarea_inner_rect(self, lh_addr_of(inner));

    const lh_math_scalar_t content_h = lh_ui_textarea_measure_content_height(self);
    const lh_math_scalar_t view_h = lh_math_rect_get_height(lh_addr_of(inner));
    const lh_math_scalar_t max_scroll = lh_math_max(0, content_h - view_h);

    self->scroll_y = lh_math_clamp(self->scroll_y, 0, max_scroll);
}

lh_bool_t
lh_ui_textarea_cursor_on_line(lh_usize_t cursor, lh_usize_t line_start, lh_usize_t line_end,
                              lh_usize_t next_offset, lh_usize_t total_length)
{
    if (cursor < line_start || cursor > line_end)
    {
        return lh_bool_false;
    }
    if (cursor < line_end)
    {
        return lh_bool_true;
    }
    if (next_offset != line_end || line_end == total_length)
    {
        return lh_bool_true;
    }
    return lh_bool_false;
}

lh_void
lh_ui_textarea_sync_scroll(lh_ui_textarea_t *self)
{
    const lh_font_t *font = lh_ui_textarea_get_font(self);

    if (lh_ptr_is_null(font))
    {
        lh_ui_textarea_set_scroll_y(self, 0);
        return;
    }

    lh_math_rect_t inner;

    lh_ui_textarea_inner_rect(self, lh_addr_of(inner));

    const lh_math_scalar_t lh = lh_ui_textarea_get_line_height(self);
    const lh_math_scalar_t max_w = lh_math_max(1, lh_math_rect_get_width(lh_addr_of(inner)) - 2);
    const lh_math_scalar_t view_h = lh_math_rect_get_height(lh_addr_of(inner));
    const lh_str_view_t text = lh_ui_textarea_get_text(self);
    const lh_usize_t length = lh_str_view_get_size(lh_addr_of(text));
    const lh_usize_t cur = lh_ui_textarea_get_cursor(self);
    lh_usize_t offset = 0U;
    lh_math_scalar_t y = 0;
    lh_math_scalar_t cursor_y = 0;

    while (offset < length)
    {
        lh_usize_t line_end = 0U;
        lh_usize_t next = 0U;

        if (!lh_font_wrap_next(font, text, offset, max_w, lh_addr_of(line_end), lh_addr_of(next),
                               lh_null))
        {
            break;
        }
        if (lh_ui_textarea_cursor_on_line(cur, offset, line_end, next, length))
        {
            cursor_y = y;
            break;
        }
        y += lh;
        offset = next;
    }

    const lh_char_t *buf = lh_ui_textarea_get_buffer(self);

    if (cur == length && length > 0U && lh_null_ne(buf) && buf[length - 1U] == lh_char_map_lf)
    {
        cursor_y = y;
    }

    if (cursor_y < self->scroll_y)
    {
        self->scroll_y = cursor_y;
    }
    else if (cursor_y + lh > self->scroll_y + view_h)
    {
        self->scroll_y = cursor_y + lh - view_h;
    }
    lh_ui_textarea_clamp_scroll(self);
}

lh_usize_t
lh_ui_textarea_hit_test_point(const lh_ui_textarea_t *self, lh_math_scalar_t px,
                              lh_math_scalar_t py)
{
    const lh_font_t *font = lh_ui_textarea_get_font(self);
    const lh_usize_t length = lh_ui_textarea_get_length(self);

    lh_return_if(lh_ptr_is_null(font) || length == 0U, 0U);

    lh_math_rect_t inner;

    lh_ui_textarea_inner_rect(self, lh_addr_of(inner));

    const lh_math_scalar_t lh = lh_ui_textarea_get_line_height(self);
    const lh_math_scalar_t max_w = lh_math_max(1, lh_math_rect_get_width(lh_addr_of(inner)) - 2);
    const lh_math_scalar_t local_x = px - lh_math_rect_get_x(lh_addr_of(inner));
    const lh_math_scalar_t target_y =
        py - lh_math_rect_get_y(lh_addr_of(inner)) + lh_ui_textarea_get_scroll_y(self);

    if (target_y < 0)
    {
        return 0U;
    }

    const lh_str_view_t text = lh_ui_textarea_get_text(self);
    lh_usize_t offset = 0U;
    lh_math_scalar_t y = 0;

    while (offset < length)
    {
        lh_usize_t line_end = 0U;
        lh_usize_t next = 0U;

        if (!lh_font_wrap_next(font, text, offset, max_w, lh_addr_of(line_end), lh_addr_of(next),
                               lh_null))
        {
            break;
        }
        if (target_y < y + lh)
        {
            lh_str_view_t line_view;

            lh_str_view_init_by_size(lh_addr_of(line_view),
                                     lh_str_view_get_data(lh_addr_of(text)) + offset,
                                     line_end - offset);
            return offset + lh_font_hit_test(font, line_view, local_x);
        }
        y += lh;
        offset = next;
    }
    return length;
}

lh_void
lh_ui_textarea_notify_change(lh_ui_textarea_t *self)
{
    if (lh_null_ne(lh_ptr_rcast(lh_void, self->change_fn)))
    {
        self->change_fn(self, lh_ui_textarea_get_text(self), self->change_context);
    }
}

lh_void
lh_ui_textarea_select_all(lh_ui_textarea_t *self)
{
    lh_assert_runtime_ref(self);
    lh_ui_textarea_set_selection(self, 0U, lh_ui_textarea_get_length(self));
}

lh_bool_t
lh_ui_textarea_delete_selection(lh_ui_textarea_t *self)
{
    lh_assert_runtime_ref(self);

    const lh_usize_t a = lh_ui_textarea_get_selection_anchor(self);
    const lh_usize_t b = lh_ui_textarea_get_cursor(self);

    if (a == b)
    {
        return lh_bool_false;
    }

    lh_char_t *buf = lh_ui_textarea_get_buffer(self);
    const lh_usize_t len = lh_ui_textarea_get_length(self);

    lh_return_if(lh_ptr_is_null(buf), lh_bool_false);

    const lh_usize_t start = lh_math_min(a, b);
    const lh_usize_t end = lh_math_max(a, b);

    if (end < len)
    {
        lh_memory_std_move(buf + start, buf + end, len - end);
    }
    self->length = len - (end - start);
    self->cursor = start;
    self->selection_anchor = start;
    return lh_bool_true;
}

lh_bool_t
lh_ui_textarea_insert_text(lh_ui_textarea_t *self, lh_str_view_t text)
{
    lh_assert_runtime_ref(self);

    lh_char_t *buf = lh_ui_textarea_get_buffer(self);

    lh_return_if(lh_ptr_is_null(buf), lh_bool_false);

    const lh_bool_t deleted = lh_ui_textarea_delete_selection(self);
    const lh_usize_t len = lh_ui_textarea_get_length(self);
    const lh_usize_t cap = lh_ui_textarea_get_capacity(self);
    const lh_usize_t cur = lh_ui_textarea_get_cursor(self);
    const lh_usize_t add_len = lh_str_view_get_size(lh_addr_of(text));
    const lh_str_cptr add_data = lh_str_view_get_data(lh_addr_of(text));

    if (add_len == 0U || lh_null_eq(add_data))
    {
        if (deleted)
        {
            lh_ui_textarea_sync_scroll(self);
            lh_ui_textarea_notify_change(self);
        }
        return deleted;
    }

    const lh_usize_t avail = cap > len ? cap - len : 0U;
    lh_usize_t copy_len = lh_math_min(add_len, avail);

    while (copy_len > 0U && !lh_str_utf8_is_valid(add_data, copy_len))
    {
        --copy_len;
    }
    if (copy_len == 0U)
    {
        if (deleted)
        {
            lh_ui_textarea_sync_scroll(self);
            lh_ui_textarea_notify_change(self);
        }
        return deleted;
    }
    if (cur < len)
    {
        lh_memory_std_move(buf + cur + copy_len, buf + cur, len - cur);
    }
    lh_memory_std_copy(buf + cur, add_data, copy_len);
    self->length = len + copy_len;
    self->cursor = cur + copy_len;
    self->selection_anchor = self->cursor;
    lh_ui_textarea_sync_scroll(self);
    lh_ui_textarea_notify_change(self);
    return lh_bool_true;
}

lh_bool_t
lh_ui_textarea_copy(const lh_ui_textarea_t *self)
{
    const lh_os_clipboard_t *clipboard = lh_ui_textarea_get_clipboard(self);

    lh_return_if(lh_null_eq(clipboard) || !lh_ui_textarea_has_selection(self), lh_bool_false);
    return lh_os_clipboard_try_set_text(clipboard, lh_ui_textarea_get_selected_text(self));
}

lh_bool_t
lh_ui_textarea_cut(lh_ui_textarea_t *self)
{
    lh_return_if(!lh_ui_textarea_copy(self), lh_bool_false);
    if (lh_ui_textarea_delete_selection(self))
    {
        lh_ui_textarea_sync_scroll(self);
        lh_ui_textarea_notify_change(self);
        return lh_bool_true;
    }
    return lh_bool_false;
}

lh_bool_t
lh_ui_textarea_paste(lh_ui_textarea_t *self)
{
    const lh_os_clipboard_t *clipboard = lh_ui_textarea_get_clipboard(self);

    lh_return_if(lh_null_eq(clipboard), lh_bool_false);

    lh_str_t text;

    lh_str_init(lh_addr_of(text));
    if (!lh_os_clipboard_try_get_text(clipboard, lh_addr_of(text)))
    {
        lh_str_deinit(lh_addr_of(text));
        return lh_bool_false;
    }

    lh_str_view_t view;

    lh_str_as_view(lh_addr_of(text), lh_addr_of(view));

    const lh_bool_t changed = lh_ui_textarea_insert_text(self, view);

    lh_str_deinit(lh_addr_of(text));
    return changed;
}

lh_void
lh_ui_textarea_move_vertical(lh_ui_textarea_t *self, lh_math_scalar_t dir, lh_bool_t extend)
{
    const lh_font_t *font = lh_ui_textarea_get_font(self);
    const lh_usize_t length = lh_ui_textarea_get_length(self);

    if (lh_ptr_is_null(font) || length == 0U)
    {
        return;
    }

    lh_math_rect_t inner;

    lh_ui_textarea_inner_rect(self, lh_addr_of(inner));

    const lh_math_scalar_t max_w = lh_math_max(1, lh_math_rect_get_width(lh_addr_of(inner)) - 2);
    const lh_str_view_t text = lh_ui_textarea_get_text(self);
    const lh_char_t *chars = lh_str_view_get_data(lh_addr_of(text));
    const lh_usize_t cur = lh_ui_textarea_get_cursor(self);
    lh_usize_t prev_start = 0U;
    lh_usize_t prev_end = 0U;
    lh_bool_t has_prev = lh_bool_false;
    lh_usize_t offset = 0U;

    while (offset < length)
    {
        lh_usize_t line_end = 0U;
        lh_usize_t next = 0U;

        if (!lh_font_wrap_next(font, text, offset, max_w, lh_addr_of(line_end), lh_addr_of(next),
                               lh_null))
        {
            break;
        }
        if (lh_ui_textarea_cursor_on_line(cur, offset, line_end, next, length))
        {
            lh_str_view_t cur_line;

            lh_str_view_init_by_size(lh_addr_of(cur_line), chars + offset, line_end - offset);

            const lh_math_scalar_t cur_x = lh_font_measure_x(font, cur_line, cur - offset);

            if (dir < 0)
            {
                if (has_prev)
                {
                    lh_str_view_t prev_line;

                    lh_str_view_init_by_size(lh_addr_of(prev_line), chars + prev_start,
                                             prev_end - prev_start);

                    const lh_usize_t dst = prev_start + lh_font_hit_test(font, prev_line, cur_x);

                    lh_ui_textarea_set_selection(self, extend ? self->selection_anchor : dst, dst);
                }
            }
            else if (next < length)
            {
                lh_usize_t next_end = 0U;
                lh_usize_t next_next = 0U;

                if (lh_font_wrap_next(font, text, next, max_w, lh_addr_of(next_end),
                                      lh_addr_of(next_next), lh_null))
                {
                    lh_str_view_t next_line;

                    lh_str_view_init_by_size(lh_addr_of(next_line), chars + next, next_end - next);

                    const lh_usize_t dst = next + lh_font_hit_test(font, next_line, cur_x);

                    lh_ui_textarea_set_selection(self, extend ? self->selection_anchor : dst, dst);
                }
            }
            else if (chars[length - 1U] == lh_char_map_lf)
            {
                lh_ui_textarea_set_selection(self, extend ? self->selection_anchor : length,
                                             length);
            }
            return;
        }
        prev_start = offset;
        prev_end = line_end;
        has_prev = lh_bool_true;
        offset = next;
    }

    if (dir < 0 && has_prev && cur == length)
    {
        lh_str_view_t prev_line;

        lh_str_view_init_by_size(lh_addr_of(prev_line), chars + prev_start, prev_end - prev_start);

        const lh_usize_t dst = prev_start + lh_font_hit_test(font, prev_line, 0);

        lh_ui_textarea_set_selection(self, extend ? self->selection_anchor : dst, dst);
    }
}

lh_void
lh_ui_textarea_move_line_edge(lh_ui_textarea_t *self, lh_bool_t to_end, lh_bool_t extend)
{
    const lh_font_t *font = lh_ui_textarea_get_font(self);
    const lh_usize_t length = lh_ui_textarea_get_length(self);

    if (lh_ptr_is_null(font) || length == 0U)
    {
        return;
    }

    lh_math_rect_t inner;

    lh_ui_textarea_inner_rect(self, lh_addr_of(inner));

    const lh_math_scalar_t max_w = lh_math_max(1, lh_math_rect_get_width(lh_addr_of(inner)) - 2);
    const lh_str_view_t text = lh_ui_textarea_get_text(self);
    const lh_usize_t cur = lh_ui_textarea_get_cursor(self);
    lh_usize_t offset = 0U;

    while (offset < length)
    {
        lh_usize_t line_end = 0U;
        lh_usize_t next = 0U;

        if (!lh_font_wrap_next(font, text, offset, max_w, lh_addr_of(line_end), lh_addr_of(next),
                               lh_null))
        {
            break;
        }
        if (lh_ui_textarea_cursor_on_line(cur, offset, line_end, next, length))
        {
            const lh_usize_t dst = to_end ? line_end : offset;

            lh_ui_textarea_set_selection(self, extend ? self->selection_anchor : dst, dst);
            return;
        }
        offset = next;
    }
}

lh_void
lh_ui_textarea_paint(const lh_ui_textarea_t *self, lh_draw_canvas_t *canvas)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(canvas);

    const lh_math_rect_t *rect = lh_ui_textarea_get_rect(self);

    lh_draw_canvas_fill_rect(canvas, rect, self->bg_color);
    lh_draw_canvas_border(canvas, rect, 1U, self->active ? self->focus_color : self->border_color);

    const lh_font_t *font = lh_ui_textarea_get_font(self);

    if (lh_ptr_is_null(font))
    {
        return;
    }

    lh_math_rect_t inner;

    lh_ui_textarea_inner_rect(self, lh_addr_of(inner));
    lh_draw_canvas_clip(canvas, lh_addr_of(inner));

    const lh_math_scalar_t inner_x = lh_math_rect_get_x(lh_addr_of(inner));
    const lh_math_scalar_t inner_y = lh_math_rect_get_y(lh_addr_of(inner));
    const lh_math_scalar_t inner_w = lh_math_rect_get_width(lh_addr_of(inner));
    const lh_math_scalar_t inner_h = lh_math_rect_get_height(lh_addr_of(inner));
    const lh_math_scalar_t max_w = lh_math_max(1, inner_w - 2);
    const lh_math_scalar_t lh = lh_ui_textarea_get_line_height(self);
    const lh_math_scalar_t scroll_y = lh_ui_textarea_get_scroll_y(self);
    const lh_str_view_t text = lh_ui_textarea_get_text(self);
    const lh_usize_t length = lh_str_view_get_size(lh_addr_of(text));
    const lh_char_t *chars = lh_str_view_get_data(lh_addr_of(text));
    const lh_usize_t cur = lh_ui_textarea_get_cursor(self);
    const lh_usize_t anc = lh_ui_textarea_get_selection_anchor(self);
    const lh_usize_t sel_start = lh_math_min(anc, cur);
    const lh_usize_t sel_end = lh_math_max(anc, cur);
    lh_usize_t offset = 0U;
    lh_math_scalar_t y = 0;

    while (offset < length)
    {
        lh_usize_t line_end = 0U;
        lh_usize_t next = 0U;

        if (!lh_font_wrap_next(font, text, offset, max_w, lh_addr_of(line_end), lh_addr_of(next),
                               lh_null))
        {
            break;
        }

        const lh_math_scalar_t draw_y = inner_y + y - scroll_y;

        if (draw_y + lh > inner_y && draw_y < inner_y + inner_h)
        {
            lh_str_view_t line_view;

            lh_str_view_init_by_size(lh_addr_of(line_view), chars + offset, line_end - offset);

            if (sel_start < sel_end && sel_end > offset && sel_start < line_end)
            {
                const lh_usize_t local_s = sel_start > offset ? sel_start - offset : 0U;
                const lh_usize_t local_e = sel_end < line_end ? sel_end - offset : line_end - offset;
                const lh_math_scalar_t x0 = lh_font_measure_x(font, line_view, local_s);
                const lh_math_scalar_t x1 = lh_font_measure_x(font, line_view, local_e);

                if (x1 > x0)
                {
                    lh_math_rect_t sel_rect;

                    lh_math_rect_init(lh_addr_of(sel_rect), inner_x + x0, draw_y, x1 - x0, lh);
                    lh_draw_canvas_fill_rect(canvas, lh_addr_of(sel_rect), self->selection_color);
                }
            }

            if (line_end > offset)
            {
                lh_math_rect_t line_rect;
                lh_ui_label_t label;

                lh_math_rect_init(lh_addr_of(line_rect), inner_x, draw_y, inner_w, lh);
                lh_ui_label_init(lh_addr_of(label), lh_addr_of(line_rect), font, line_view,
                                 self->text_color);
                lh_ui_label_paint(lh_addr_of(label), canvas);
            }

            if (self->active && lh_ui_textarea_cursor_on_line(cur, offset, line_end, next, length))
            {
                const lh_math_scalar_t cx = lh_font_measure_x(font, line_view, cur - offset);
                lh_math_rect_t caret_rect;

                lh_math_rect_init(lh_addr_of(caret_rect), inner_x + cx, draw_y, 2, lh);
                lh_draw_canvas_fill_rect(canvas, lh_addr_of(caret_rect), self->cursor_color);
            }
        }

        y += lh;
        offset = next;
    }

    if (self->active &&
        (length == 0U || (cur == length && lh_null_ne(chars) && chars[length - 1U] == lh_char_map_lf)))
    {
        const lh_math_scalar_t draw_y = inner_y + y - scroll_y;

        if (draw_y + lh > inner_y && draw_y < inner_y + inner_h)
        {
            lh_math_rect_t caret_rect;

            lh_math_rect_init(lh_addr_of(caret_rect), inner_x, draw_y, 2, lh);
            lh_draw_canvas_fill_rect(canvas, lh_addr_of(caret_rect), self->cursor_color);
        }
    }

    lh_draw_canvas_unclip(canvas);
}

lh_bool_t
lh_ui_textarea_try_handle(lh_ui_textarea_t *self, const lh_input_event_t *event)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(event);

    const lh_input_kind_t kind = lh_input_event_get_kind(event);

    if (kind == lh_input_kind_pointer_down &&
        lh_input_event_get_button(event) == lh_input_button_primary)
    {
        const lh_math_scalar_t px = lh_input_coord_to_int(lh_input_event_get_x(event));
        const lh_math_scalar_t py = lh_input_coord_to_int(lh_input_event_get_y(event));
        lh_math_point_t point;

        lh_math_point_init(lh_addr_of(point), px, py);

        const lh_bool_t inside =
            lh_math_rect_contains_point(lh_ui_textarea_get_rect(self), point);
        const lh_bool_t was_active = self->active;

        self->active = inside;
        self->dragging = inside;
        if (inside)
        {
            const lh_usize_t pos = lh_ui_textarea_hit_test_point(self, px, py);
            const lh_bool_t shift =
                (lh_input_event_get_mods(event) & LH_INPUT_MODS_SHIFT) != 0U;

            lh_ui_textarea_set_selection(self, shift ? self->selection_anchor : pos, pos);
            lh_ui_textarea_sync_scroll(self);
            return lh_bool_true;
        }
        return was_active != inside;
    }

    if (kind == lh_input_kind_pointer_move && self->dragging && self->active)
    {
        const lh_math_scalar_t px = lh_input_coord_to_int(lh_input_event_get_x(event));
        const lh_math_scalar_t py = lh_input_coord_to_int(lh_input_event_get_y(event));
        const lh_usize_t pos = lh_ui_textarea_hit_test_point(self, px, py);

        if (pos != self->cursor)
        {
            lh_ui_textarea_set_selection(self, self->selection_anchor, pos);
            lh_ui_textarea_sync_scroll(self);
            return lh_bool_true;
        }
        return lh_bool_false;
    }

    if (kind == lh_input_kind_pointer_up &&
        lh_input_event_get_button(event) == lh_input_button_primary)
    {
        self->dragging = lh_bool_false;
        return lh_bool_false;
    }

    if (kind == lh_input_kind_wheel)
    {
        lh_math_point_t point;

        lh_math_point_init(lh_addr_of(point), lh_input_coord_to_int(lh_input_event_get_x(event)),
                           lh_input_coord_to_int(lh_input_event_get_y(event)));
        if (!lh_math_rect_contains_point(lh_ui_textarea_get_rect(self), point))
        {
            return lh_bool_false;
        }

        const lh_s32_t dy = lh_input_event_get_dy(event);
        const lh_math_scalar_t old_scroll = self->scroll_y;
        const lh_math_scalar_t delta =
            lh_cast_static(lh_math_scalar_t, -(dy * self->wheel_step) / LH_INPUT_WHEEL_NOTCH);

        lh_ui_textarea_set_scroll_y(self, self->scroll_y + delta);
        lh_ui_textarea_clamp_scroll(self);
        return self->scroll_y != old_scroll ? lh_bool_true : lh_bool_false;
    }

    if (!self->active)
    {
        return lh_bool_false;
    }

    if (kind == lh_input_kind_text)
    {
        const lh_u32_t code = lh_input_event_get_code(event);
        const lh_u32_t mods = lh_input_event_get_mods(event);
        const lh_bool_t accel = (mods & (LH_INPUT_MODS_CONTROL | LH_INPUT_MODS_META)) != 0U;

        if (code == 0x01U || (accel && (code == 'a' || code == 'A')))
        {
            lh_ui_textarea_select_all(self);
            return lh_bool_true;
        }
        if (code == 0x03U || (accel && (code == 'c' || code == 'C')))
        {
            return lh_ui_textarea_copy(self);
        }
        if (code == 0x18U || (accel && (code == 'x' || code == 'X')))
        {
            return lh_ui_textarea_cut(self);
        }
        if (code == 0x16U || (accel && (code == 'v' || code == 'V')))
        {
            return lh_ui_textarea_paste(self);
        }
        if (code < 0x20U || code == 0x7FU || accel)
        {
            return lh_bool_false;
        }

        lh_char_t encoded[4];
        const lh_u32_t bytes = lh_str_utf8_get_encoded_size(code);

        lh_return_if(bytes == 0U, lh_bool_false);
        lh_str_utf8_encode(encoded, bytes, code);

        lh_str_view_t view;

        lh_str_view_init_by_size(lh_addr_of(view), encoded, bytes);
        return lh_ui_textarea_insert_text(self, view);
    }

    if (kind != lh_input_kind_key_down)
    {
        return lh_bool_false;
    }

    const lh_key_t key = lh_input_event_get_key(event);
    const lh_bool_t shift = (lh_input_event_get_mods(event) & LH_INPUT_MODS_SHIFT) != 0U;
    lh_char_t *buf = lh_ui_textarea_get_buffer(self);
    const lh_usize_t len = lh_ui_textarea_get_length(self);
    const lh_usize_t cur = lh_ui_textarea_get_cursor(self);

    if (key == lh_key_enter)
    {
        const lh_char_t lf = lh_char_map_lf;
        lh_str_view_t view;

        lh_str_view_init_by_size(lh_addr_of(view), lh_addr_of(lf), 1U);
        return lh_ui_textarea_insert_text(self, view);
    }

    if (key == lh_key_tab)
    {
        const lh_char_t ht = lh_char_map_ht;
        lh_str_view_t view;

        lh_str_view_init_by_size(lh_addr_of(view), lh_addr_of(ht), 1U);
        return lh_ui_textarea_insert_text(self, view);
    }

    if (key == lh_key_backspace)
    {
        if (lh_ui_textarea_delete_selection(self))
        {
            lh_ui_textarea_sync_scroll(self);
            lh_ui_textarea_notify_change(self);
            return lh_bool_true;
        }
        if (cur == 0U || lh_ptr_is_null(buf))
        {
            return lh_bool_false;
        }
        const lh_usize_t prev_cur = lh_str_utf8_get_prev_boundary(buf, cur);

        lh_ui_textarea_set_selection(self, prev_cur, cur);
        lh_ui_textarea_delete_selection(self);
        lh_ui_textarea_sync_scroll(self);
        lh_ui_textarea_notify_change(self);
        return lh_bool_true;
    }

    if (key == lh_key_delete)
    {
        if (lh_ui_textarea_delete_selection(self))
        {
            lh_ui_textarea_sync_scroll(self);
            lh_ui_textarea_notify_change(self);
            return lh_bool_true;
        }
        if (cur >= len || lh_ptr_is_null(buf))
        {
            return lh_bool_false;
        }
        const lh_usize_t next_cur = lh_str_utf8_get_next_boundary(buf, len, cur);

        lh_ui_textarea_set_selection(self, cur, next_cur);
        lh_ui_textarea_delete_selection(self);
        lh_ui_textarea_sync_scroll(self);
        lh_ui_textarea_notify_change(self);
        return lh_bool_true;
    }

    if (key == lh_key_left)
    {
        if (!shift && lh_ui_textarea_has_selection(self))
        {
            const lh_usize_t dst = lh_math_min(self->selection_anchor, cur);

            lh_ui_textarea_set_cursor(self, dst);
        }
        else if (cur > 0U && lh_null_ne(buf))
        {
            const lh_usize_t dst = lh_str_utf8_get_prev_boundary(buf, cur);

            lh_ui_textarea_set_selection(self, shift ? self->selection_anchor : dst, dst);
        }
        else
        {
            return lh_bool_false;
        }
        lh_ui_textarea_sync_scroll(self);
        return lh_bool_true;
    }

    if (key == lh_key_right)
    {
        if (!shift && lh_ui_textarea_has_selection(self))
        {
            const lh_usize_t dst = lh_math_max(self->selection_anchor, cur);

            lh_ui_textarea_set_cursor(self, dst);
        }
        else if (cur < len && lh_null_ne(buf))
        {
            const lh_usize_t dst = lh_str_utf8_get_next_boundary(buf, len, cur);

            lh_ui_textarea_set_selection(self, shift ? self->selection_anchor : dst, dst);
        }
        else
        {
            return lh_bool_false;
        }
        lh_ui_textarea_sync_scroll(self);
        return lh_bool_true;
    }

    if (key == lh_key_up)
    {
        lh_ui_textarea_move_vertical(self, -1, shift);
        lh_ui_textarea_sync_scroll(self);
        return lh_bool_true;
    }

    if (key == lh_key_down)
    {
        lh_ui_textarea_move_vertical(self, 1, shift);
        lh_ui_textarea_sync_scroll(self);
        return lh_bool_true;
    }

    if (key == lh_key_home)
    {
        lh_ui_textarea_move_line_edge(self, lh_bool_false, shift);
        lh_ui_textarea_sync_scroll(self);
        return lh_bool_true;
    }

    if (key == lh_key_end)
    {
        lh_ui_textarea_move_line_edge(self, lh_bool_true, shift);
        lh_ui_textarea_sync_scroll(self);
        return lh_bool_true;
    }

    return lh_bool_false;
}

const lh_math_rect_t *
lh_ui_textarea_widget_get_rect(const lh_ptr instance)
{
    return lh_ui_textarea_get_rect(lh_cast_static(const lh_ui_textarea_t *, instance));
}

lh_void
lh_ui_textarea_widget_arrange(lh_ptr instance, const lh_math_rect_t *rect)
{
    lh_ui_textarea_set_rect(lh_cast_static(lh_ui_textarea_t *, instance), rect);
}

lh_void
lh_ui_textarea_widget_paint(const lh_ptr instance, lh_draw_canvas_t *canvas)
{
    lh_ui_textarea_paint(lh_cast_static(const lh_ui_textarea_t *, instance), canvas);
}

lh_bool_t
lh_ui_textarea_widget_try_handle(lh_ptr instance, const lh_input_event_t *event)
{
    return lh_ui_textarea_try_handle(lh_cast_static(lh_ui_textarea_t *, instance), event);
}

lh_void
lh_ui_textarea_widget_set_active(lh_ptr instance, lh_bool_t active)
{
    lh_ui_textarea_set_active(lh_cast_static(lh_ui_textarea_t *, instance), active);
}

static const lh_ui_widget_api_t lh_ui_textarea_widget_api = {
    lh_ui_textarea_widget_get_rect,   lh_null,
    lh_ui_textarea_widget_arrange,    lh_ui_textarea_widget_paint,
    lh_ui_textarea_widget_try_handle, lh_ui_textarea_widget_set_active};

const lh_ui_widget_api_t *
lh_ui_textarea_get_widget_api(void)
{
    return lh_addr_of(lh_ui_textarea_widget_api);
}
