/**
 * @file list.c
 * @brief An OS-free selectable UI list.
 */

#include <lh/ui/list.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

const lh_math_rect_t *
lh_ui_list_get_rect(const lh_ui_list_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->rect);
}

lh_void
lh_ui_list_set_rect(lh_ui_list_t *self, const lh_math_rect_t *rect)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(rect);
    self->rect = *rect;
}

const lh_str_view_t *
lh_ui_list_get_items(const lh_ui_list_t *self)
{
    lh_assert_runtime_ref(self);
    return self->items;
}

lh_void
lh_ui_list_set_items(lh_ui_list_t *self, const lh_str_view_t *items)
{
    lh_assert_runtime_ref(self);
    self->items = items;
}

lh_usize_t
lh_ui_list_get_count(const lh_ui_list_t *self)
{
    lh_assert_runtime_ref(self);
    return self->count;
}

lh_void
lh_ui_list_set_count(lh_ui_list_t *self, lh_usize_t count)
{
    lh_assert_runtime_ref(self);
    self->count = count;
}

lh_math_scalar_t
lh_ui_list_get_row_height(const lh_ui_list_t *self)
{
    lh_assert_runtime_ref(self);
    return self->row_height;
}

lh_void
lh_ui_list_set_row_height(lh_ui_list_t *self, lh_math_scalar_t row_height)
{
    lh_assert_runtime_ref(self);
    self->row_height = row_height;
}

lh_math_scalar_t
lh_ui_list_get_scroll_y(const lh_ui_list_t *self)
{
    lh_assert_runtime_ref(self);
    return self->scroll_y;
}

lh_math_scalar_t
lh_ui_list_get_max_scroll_y(const lh_ui_list_t *self)
{
    const lh_math_scalar_t row_height = lh_ui_list_get_row_height(self);
    const lh_usize_t count = lh_ui_list_get_count(self);
    if (lh_math_le(row_height, 0) || lh_math_eq(count, 0U))
    {
        return 0;
    }
    const lh_math_scalar_t content_h = lh_cast_static(lh_math_scalar_t, count) * row_height;
    const lh_math_scalar_t view_h = lh_math_rect_get_height(lh_ui_list_get_rect(self));
    return lh_math_gt(content_h, view_h) ? (content_h - view_h) : 0;
}

lh_void
lh_ui_list_set_scroll_y(lh_ui_list_t *self, lh_math_scalar_t scroll_y)
{
    lh_assert_runtime_ref(self);
    const lh_math_scalar_t max_scroll = lh_ui_list_get_max_scroll_y(self);
    self->scroll_y = lh_math_clamp(scroll_y, 0, max_scroll);
}

lh_sindex_t
lh_ui_list_get_selected(const lh_ui_list_t *self)
{
    lh_assert_runtime_ref(self);
    return self->selected;
}

lh_void
lh_ui_list_set_selected(lh_ui_list_t *self, lh_sindex_t selected)
{
    lh_assert_runtime_ref(self);
    self->selected = selected;
}

lh_sindex_t
lh_ui_list_get_hovered(const lh_ui_list_t *self)
{
    lh_assert_runtime_ref(self);
    return self->hovered;
}

lh_void
lh_ui_list_set_hovered(lh_ui_list_t *self, lh_sindex_t hovered)
{
    lh_assert_runtime_ref(self);
    self->hovered = hovered;
}

lh_bool_t
lh_ui_list_is_active(const lh_ui_list_t *self)
{
    lh_assert_runtime_ref(self);
    return self->active;
}

lh_void
lh_ui_list_set_active(lh_ui_list_t *self, lh_bool_t active)
{
    lh_assert_runtime_ref(self);
    self->active = active;
}

const lh_font_t *
lh_ui_list_get_font(const lh_ui_list_t *self)
{
    lh_assert_runtime_ref(self);
    return self->font;
}

lh_void
lh_ui_list_set_font(lh_ui_list_t *self, const lh_font_t *font)
{
    lh_assert_runtime_ref(self);
    self->font = font;
}

lh_u32_t
lh_ui_list_get_bg_color(const lh_ui_list_t *self)
{
    lh_assert_runtime_ref(self);
    return self->bg_color;
}

lh_u32_t
lh_ui_list_get_item_color(const lh_ui_list_t *self)
{
    lh_assert_runtime_ref(self);
    return self->item_color;
}

lh_u32_t
lh_ui_list_get_hover_color(const lh_ui_list_t *self)
{
    lh_assert_runtime_ref(self);
    return self->hover_color;
}

lh_u32_t
lh_ui_list_get_selected_color(const lh_ui_list_t *self)
{
    lh_assert_runtime_ref(self);
    return self->selected_color;
}

lh_u32_t
lh_ui_list_get_text_color(const lh_ui_list_t *self)
{
    lh_assert_runtime_ref(self);
    return self->text_color;
}

lh_u32_t
lh_ui_list_get_focus_color(const lh_ui_list_t *self)
{
    lh_assert_runtime_ref(self);
    return self->focus_color;
}

lh_ui_list_select_fn_ptr
lh_ui_list_get_on_select(const lh_ui_list_t *self)
{
    lh_assert_runtime_ref(self);
    return self->select_fn;
}

lh_ptr
lh_ui_list_get_select_context(const lh_ui_list_t *self)
{
    lh_assert_runtime_ref(self);
    return self->select_context;
}

lh_void
lh_ui_list_set_colors(lh_ui_list_t *self, lh_u32_t bg_color, lh_u32_t item_color,
                      lh_u32_t hover_color, lh_u32_t selected_color, lh_u32_t text_color)
{
    lh_assert_runtime_ref(self);
    self->bg_color = bg_color;
    self->item_color = item_color;
    self->hover_color = hover_color;
    self->selected_color = selected_color;
    self->text_color = text_color;
}

lh_void
lh_ui_list_set_focus_color(lh_ui_list_t *self, lh_u32_t focus_color)
{
    lh_assert_runtime_ref(self);
    self->focus_color = focus_color;
}

lh_void
lh_ui_list_set_on_select(lh_ui_list_t *self, lh_ui_list_select_fn_ptr fn, lh_ptr context)
{
    lh_assert_runtime_ref(self);
    self->select_fn = fn;
    self->select_context = context;
}

lh_void
lh_ui_list_init(lh_ui_list_t *self, const lh_math_rect_t *rect, const lh_str_view_t *items,
                lh_usize_t count, lh_math_scalar_t row_height)
{
    lh_assert_runtime_ref(self);
    lh_ui_list_set_rect(self, rect);
    lh_ui_list_set_items(self, items);
    lh_ui_list_set_count(self, count);
    lh_ui_list_set_row_height(self, row_height);
    self->scroll_y = 0;
    lh_ui_list_set_selected(self, -1);
    lh_ui_list_set_hovered(self, -1);
    lh_ui_list_set_active(self, lh_bool_false);
    lh_ui_list_set_font(self, lh_null);
    lh_ui_list_set_colors(self, 0x18222DFFU, 0x22303FFFU, 0x2E4257FFU, 0x3A6899FFU, 0xF0F4F8FFU);
    lh_ui_list_set_focus_color(self, 0xFFD24AFFU);
    lh_ui_list_set_on_select(self, lh_null, lh_null);
}

lh_sindex_t
lh_ui_list_hit_row(const lh_ui_list_t *self, lh_math_scalar_t x, lh_math_scalar_t y)
{
    const lh_math_rect_t *rect = lh_ui_list_get_rect(self);
    lh_math_point_t point;
    lh_math_point_init(lh_addr_of(point), x, y);
    lh_return_ifn(lh_math_rect_contains_point(rect, point), -1);

    const lh_math_scalar_t row_height = lh_ui_list_get_row_height(self);
    lh_return_if(lh_math_le(row_height, 0), -1);

    const lh_usize_t row = lh_cast_static(
        lh_usize_t, (y - lh_math_rect_get_y(rect) + lh_ui_list_get_scroll_y(self)) / row_height);
    lh_return_ifn(lh_math_lt(row, lh_ui_list_get_count(self)), -1);
    return lh_cast_static(lh_sindex_t, row);
}

lh_bool_t
lh_ui_list_try_handle(lh_ui_list_t *self, const lh_input_event_t *event)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(event);

    const lh_input_kind_t kind = lh_input_event_get_kind(event);
    if (kind == lh_input_kind_pointer_move || kind == lh_input_kind_pointer_enter)
    {
        const lh_sindex_t row =
            lh_ui_list_hit_row(self, lh_input_coord_to_int(lh_input_event_get_x(event)),
                               lh_input_coord_to_int(lh_input_event_get_y(event)));
        lh_return_if(lh_math_eq(row, lh_ui_list_get_hovered(self)), lh_bool_false);
        lh_ui_list_set_hovered(self, row);
        return lh_bool_true;
    }

    if (kind == lh_input_kind_pointer_leave || kind == lh_input_kind_pointer_cancel)
    {
        lh_return_if(lh_math_eq(lh_ui_list_get_hovered(self), -1), lh_bool_false);
        lh_ui_list_set_hovered(self, -1);
        return lh_bool_true;
    }

    if (kind == lh_input_kind_click)
    {
        const lh_sindex_t row =
            lh_ui_list_hit_row(self, lh_input_coord_to_int(lh_input_event_get_x(event)),
                               lh_input_coord_to_int(lh_input_event_get_y(event)));
        lh_return_if(lh_math_lt(row, 0), lh_bool_false);
        const lh_bool_t changed = lh_math_ne(row, lh_ui_list_get_selected(self));
        lh_ui_list_set_selected(self, row);
        lh_ui_list_select_fn_ptr fn = lh_ui_list_get_on_select(self);
        if (changed && lh_null_ne(lh_ptr_rcast(lh_void, fn)))
        {
            fn(self, lh_cast_static(lh_usize_t, row), lh_ui_list_get_select_context(self));
        }
        return changed;
    }

    if (kind == lh_input_kind_wheel)
    {
        const lh_s32_t dy = lh_input_event_get_dy(event);
        lh_return_if(lh_math_eq(dy, 0), lh_bool_false);
        const lh_math_scalar_t row_height = lh_ui_list_get_row_height(self);
        lh_math_scalar_t step =
            lh_cast_static(lh_math_scalar_t, -(dy * row_height) / LH_INPUT_WHEEL_NOTCH);
        if (lh_math_eq(step, 0))
        {
            step = lh_math_gt(dy, 0) ? -1 : 1;
        }
        const lh_math_scalar_t prev_scroll = lh_ui_list_get_scroll_y(self);
        lh_ui_list_set_scroll_y(self, prev_scroll + step);
        return lh_math_ne(lh_ui_list_get_scroll_y(self), prev_scroll);
    }

    if (kind == lh_input_kind_navigate && lh_ui_list_is_active(self))
    {
        const lh_usize_t count = lh_ui_list_get_count(self);
        lh_return_if(lh_math_eq(count, 0U), lh_bool_false);

        const lh_s32_t dy = lh_input_event_get_dy(event);
        const lh_s32_t dx = lh_input_event_get_dx(event);
        const lh_s32_t delta = lh_math_ne(dy, 0) ? dy : dx;
        lh_return_if(lh_math_eq(delta, 0), lh_bool_false);

        const lh_sindex_t current = lh_ui_list_get_selected(self);
        lh_sindex_t next = 0;
        if (lh_math_lt(current, 0))
        {
            next = lh_math_gt(delta, 0) ? 0 : lh_cast_static(lh_sindex_t, count - 1U);
        }
        else if (lh_math_gt(delta, 0))
        {
            next = lh_math_ge(current + 1, lh_cast_static(lh_sindex_t, count)) ? 0 : current + 1;
        }
        else
        {
            next = lh_math_eq(current, 0) ? lh_cast_static(lh_sindex_t, count - 1U) : current - 1;
        }

        lh_ui_list_set_selected(self, next);
        const lh_math_scalar_t row_height = lh_ui_list_get_row_height(self);
        if (lh_math_gt(row_height, 0))
        {
            const lh_math_scalar_t row_top = lh_cast_static(lh_math_scalar_t, next) * row_height;
            const lh_math_scalar_t row_bottom = row_top + row_height;
            const lh_math_scalar_t view_h = lh_math_rect_get_height(lh_ui_list_get_rect(self));
            const lh_math_scalar_t scroll_y = lh_ui_list_get_scroll_y(self);
            if (lh_math_lt(row_top, scroll_y))
            {
                lh_ui_list_set_scroll_y(self, row_top);
            }
            else if (lh_math_gt(row_bottom, scroll_y + view_h))
            {
                lh_ui_list_set_scroll_y(self, row_bottom - view_h);
            }
        }
        lh_ui_list_select_fn_ptr fn = lh_ui_list_get_on_select(self);
        if (lh_null_ne(lh_ptr_rcast(lh_void, fn)))
        {
            fn(self, lh_cast_static(lh_usize_t, next), lh_ui_list_get_select_context(self));
        }
        return lh_bool_true;
    }

    return lh_bool_false;
}

lh_void
lh_ui_list_paint(const lh_ui_list_t *self, lh_draw_canvas_t *canvas)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(canvas);

    const lh_math_rect_t *rect = lh_ui_list_get_rect(self);
    lh_draw_canvas_fill_rect(canvas, rect, lh_ui_list_get_bg_color(self));

    const lh_usize_t count = lh_ui_list_get_count(self);
    const lh_math_scalar_t row_height = lh_ui_list_get_row_height(self);
    if (lh_math_gt(count, 0U) && lh_math_gt(row_height, 0))
    {
        lh_draw_canvas_clip(canvas, rect);

        const lh_math_scalar_t list_x = lh_math_rect_get_x(rect);
        const lh_math_scalar_t list_y = lh_math_rect_get_y(rect);
        const lh_math_scalar_t list_w = lh_math_rect_get_width(rect);
        const lh_math_scalar_t list_bottom = list_y + lh_math_rect_get_height(rect);
        const lh_sindex_t selected = lh_ui_list_get_selected(self);
        const lh_sindex_t hovered = lh_ui_list_get_hovered(self);
        const lh_font_t *font = lh_ui_list_get_font(self);
        const lh_str_view_t *items = lh_ui_list_get_items(self);
        const lh_math_scalar_t scroll_y = lh_ui_list_get_scroll_y(self);
        const lh_usize_t first_row =
            lh_math_gt(scroll_y, 0) ? lh_cast_static(lh_usize_t, scroll_y / row_height) : 0U;

        for (lh_usize_t i = first_row; i < count; ++i)
        {
            const lh_math_scalar_t row_y =
                list_y + lh_cast_static(lh_math_scalar_t, i) * row_height - scroll_y;
            if (lh_math_le(row_y + row_height, list_y))
            {
                continue;
            }
            if (lh_math_ge(row_y, list_bottom))
            {
                break;
            }

            lh_math_rect_t row_rect;
            lh_math_rect_init(lh_addr_of(row_rect), list_x, row_y, list_w, row_height);

            lh_u32_t row_color = lh_ui_list_get_item_color(self);
            if (lh_math_eq(lh_cast_static(lh_sindex_t, i), selected))
            {
                row_color = lh_ui_list_get_selected_color(self);
            }
            else if (lh_math_eq(lh_cast_static(lh_sindex_t, i), hovered))
            {
                row_color = lh_ui_list_get_hover_color(self);
            }
            lh_draw_canvas_fill_rect(canvas, lh_addr_of(row_rect), row_color);

            if (lh_null_ne(font) && lh_null_ne(items))
            {
                lh_math_rect_t label_rect;
                lh_math_rect_init(lh_addr_of(label_rect), list_x + 4, row_y,
                                  lh_math_gt(list_w, 4) ? list_w - 4 : 0, row_height);
                lh_ui_label_t label;
                lh_ui_label_init(lh_addr_of(label), lh_addr_of(label_rect), font, items[i],
                                 lh_ui_list_get_text_color(self));
                lh_ui_label_set_align(lh_addr_of(label), lh_ui_align_start, lh_ui_align_center);
                lh_ui_label_paint(lh_addr_of(label), canvas);
            }
        }

        lh_draw_canvas_unclip(canvas);
    }

    if (lh_ui_list_is_active(self))
    {
        const lh_math_scalar_t x = lh_math_rect_get_x(rect);
        const lh_math_scalar_t y = lh_math_rect_get_y(rect);
        const lh_math_scalar_t w = lh_math_rect_get_width(rect);
        const lh_math_scalar_t h = lh_math_rect_get_height(rect);
        const lh_math_scalar_t t = 2;
        if (lh_math_gt(w, 0) && lh_math_gt(h, 0))
        {
            lh_math_rect_t strip;
            lh_math_rect_init(lh_addr_of(strip), x, y, w, lh_math_min(t, h));
            lh_draw_canvas_fill_rect(canvas, lh_addr_of(strip), lh_ui_list_get_focus_color(self));
            if (lh_math_gt(h, t))
            {
                const lh_math_scalar_t bh = lh_math_min(t, h - t);
                lh_math_rect_init(lh_addr_of(strip), x, y + h - bh, w, bh);
                lh_draw_canvas_fill_rect(canvas, lh_addr_of(strip),
                                         lh_ui_list_get_focus_color(self));
            }
        }
    }
}

const lh_math_rect_t *
lh_ui_list_widget_get_rect(const lh_ptr instance)
{
    return lh_ui_list_get_rect(lh_cast_static(const lh_ui_list_t *, instance));
}

lh_void
lh_ui_list_widget_measure(const lh_ptr instance, const lh_math_size_t *available,
                          lh_math_size_t *out_desired)
{
    (void)available;
    const lh_ui_list_t *self = lh_cast_static(const lh_ui_list_t *, instance);
    const lh_math_rect_t *rect = lh_ui_list_get_rect(self);
    const lh_math_scalar_t height = lh_cast_static(lh_math_scalar_t, lh_ui_list_get_count(self)) *
                                    lh_ui_list_get_row_height(self);
    lh_math_size_init(out_desired, lh_math_rect_get_width(rect), height);
}

lh_void
lh_ui_list_widget_arrange(lh_ptr instance, const lh_math_rect_t *rect)
{
    lh_ui_list_set_rect(lh_cast_static(lh_ui_list_t *, instance), rect);
}

lh_void
lh_ui_list_widget_paint(const lh_ptr instance, lh_draw_canvas_t *canvas)
{
    lh_ui_list_paint(lh_cast_static(const lh_ui_list_t *, instance), canvas);
}

lh_bool_t
lh_ui_list_widget_try_handle(lh_ptr instance, const lh_input_event_t *event)
{
    return lh_ui_list_try_handle(lh_cast_static(lh_ui_list_t *, instance), event);
}

lh_void
lh_ui_list_widget_set_active(lh_ptr instance, lh_bool_t active)
{
    lh_ui_list_set_active(lh_cast_static(lh_ui_list_t *, instance), active);
}

static const lh_ui_widget_api_t lh_ui_list_widget_api = {
    lh_ui_list_widget_get_rect, lh_ui_list_widget_measure,    lh_ui_list_widget_arrange,
    lh_ui_list_widget_paint,    lh_ui_list_widget_try_handle, lh_ui_list_widget_set_active};

const lh_ui_widget_api_t *
lh_ui_list_get_widget_api(void)
{
    return lh_addr_of(lh_ui_list_widget_api);
}
