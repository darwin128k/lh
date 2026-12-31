/**
 * @file radio.c
 * @brief An OS-free UI radio button group.
 */

#include <lh/ui/radio.h>

#include <lh/core/assert/runtime.h>
#include <lh/ui/label.h>

const lh_math_rect_t *
lh_ui_radio_get_rect(const lh_ui_radio_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->rect);
}

lh_void
lh_ui_radio_set_rect(lh_ui_radio_t *self, const lh_math_rect_t *rect)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(rect);
    self->rect = *rect;
}

lh_usize_t
lh_ui_radio_get_count(const lh_ui_radio_t *self)
{
    lh_assert_runtime_ref(self);
    return self->count;
}

lh_sindex_t
lh_ui_radio_get_selected(const lh_ui_radio_t *self)
{
    lh_assert_runtime_ref(self);
    return self->selected;
}

lh_void
lh_ui_radio_set_selected(lh_ui_radio_t *self, lh_sindex_t index)
{
    lh_assert_runtime_ref(self);
    const lh_usize_t count = lh_ui_radio_get_count(self);
    if (count == 0U || index < 0)
    {
        self->selected = (count == 0U) ? -1 : 0;
        return;
    }
    const lh_sindex_t max_idx = lh_cast_static(lh_sindex_t, count - 1U);
    self->selected = lh_math_clamp(index, 0, max_idx);
}

lh_math_scalar_t
lh_ui_radio_get_row_height(const lh_ui_radio_t *self)
{
    lh_assert_runtime_ref(self);
    return self->row_height;
}

const lh_font_t *
lh_ui_radio_get_font(const lh_ui_radio_t *self)
{
    lh_assert_runtime_ref(self);
    return self->font;
}

lh_void
lh_ui_radio_set_font(lh_ui_radio_t *self, const lh_font_t *font)
{
    lh_assert_runtime_ref(self);
    self->font = font;
}

lh_bool_t
lh_ui_radio_is_active(const lh_ui_radio_t *self)
{
    lh_assert_runtime_ref(self);
    return self->active;
}

lh_void
lh_ui_radio_set_active(lh_ui_radio_t *self, lh_bool_t active)
{
    lh_assert_runtime_ref(self);
    self->active = active;
}

lh_void
lh_ui_radio_set_colors(lh_ui_radio_t *self, lh_u32_t circle_color, lh_u32_t dot_color,
                       lh_u32_t text_color, lh_u32_t focus_color)
{
    lh_assert_runtime_ref(self);
    self->circle_color = circle_color;
    self->dot_color = dot_color;
    self->text_color = text_color;
    self->focus_color = focus_color;
}

lh_void
lh_ui_radio_set_on_change(lh_ui_radio_t *self, lh_ui_radio_change_fn_ptr fn, lh_ptr context)
{
    lh_assert_runtime_ref(self);
    self->change_fn = fn;
    self->change_context = context;
}

lh_void
lh_ui_radio_init(lh_ui_radio_t *self, const lh_math_rect_t *rect, const lh_str_view_t *items,
                 lh_usize_t count, lh_math_scalar_t row_height, const lh_font_t *font)
{
    lh_assert_runtime_ref(self);
    lh_ui_radio_set_rect(self, rect);
    self->items = items;
    self->count = count;
    self->selected = (count > 0U) ? 0 : -1;
    self->row_height = lh_math_max(1, row_height);
    lh_ui_radio_set_font(self, font);
    lh_ui_radio_set_active(self, lh_bool_false);
    lh_ui_radio_set_colors(self, 0x2A3A4AFFU, 0x4EA1FFFFU, 0xF0F4F8FFU, 0x7AB8FFFFU);
    lh_ui_radio_set_on_change(self, lh_null, lh_null);
}

lh_void
lh_ui_radio_measure(const lh_ui_radio_t *self, const lh_math_size_t *available,
                    lh_math_size_t *out_desired)
{
    lh_assert_runtime_ref(available);
    lh_assert_runtime_ref(out_desired);
    const lh_math_scalar_t total_h = lh_cast_static(lh_math_scalar_t, lh_ui_radio_get_count(self)) *
                                     lh_ui_radio_get_row_height(self);
    const lh_math_scalar_t rect_w = lh_math_rect_get_width(lh_ui_radio_get_rect(self));
    const lh_math_scalar_t w = (rect_w > 0) ? rect_w : lh_math_size_get_width(available);
    lh_math_size_init(out_desired, w, total_h);
}

lh_void
lh_ui_radio_paint(const lh_ui_radio_t *self, lh_draw_canvas_t *canvas)
{
    const lh_math_rect_t *rect = lh_ui_radio_get_rect(self);
    const lh_math_scalar_t x = lh_math_rect_get_x(rect);
    const lh_math_scalar_t y = lh_math_rect_get_y(rect);
    const lh_math_scalar_t w = lh_math_rect_get_width(rect);
    const lh_math_scalar_t h = lh_math_rect_get_height(rect);
    if (w <= 0 || h <= 0)
    {
        return;
    }

    const lh_usize_t count = lh_ui_radio_get_count(self);
    const lh_sindex_t selected = lh_ui_radio_get_selected(self);
    const lh_math_scalar_t row_h = lh_ui_radio_get_row_height(self);
    const lh_math_scalar_t box_size = lh_math_min(w, lh_math_clamp(row_h - 4, 8, row_h));
    const lh_u16_t outer_r = lh_cast_static(lh_u16_t, box_size / 2);

    lh_draw_canvas_clip(canvas, rect);
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        const lh_math_scalar_t row_y = y + lh_cast_static(lh_math_scalar_t, i) * row_h;
        if (row_y >= y + h)
        {
            break;
        }
        const lh_math_scalar_t circle_y = row_y + (row_h - box_size) / 2;
        lh_math_rect_t circle_rect;
        lh_math_rect_init(lh_addr_of(circle_rect), x, circle_y, box_size, box_size);
        lh_draw_canvas_fill_round(canvas, lh_addr_of(circle_rect), outer_r, self->circle_color);

        if (lh_cast_static(lh_sindex_t, i) == selected)
        {
            const lh_math_scalar_t pad = lh_math_max(2, box_size / 4);
            const lh_math_scalar_t dot_size = lh_math_max(2, box_size - pad * 2);
            lh_math_rect_t dot_rect;
            lh_math_rect_init(lh_addr_of(dot_rect), x + pad, circle_y + pad, dot_size, dot_size);
            lh_draw_canvas_fill_round(canvas, lh_addr_of(dot_rect),
                                      lh_cast_static(lh_u16_t, dot_size / 2), self->dot_color);
        }

        if (lh_null_ne(self->font) && lh_null_ne(self->items) && w > box_size + 6)
        {
            lh_math_rect_t lbl_rect;
            lh_math_rect_init(lh_addr_of(lbl_rect), x + box_size + 6, row_y, w - (box_size + 6),
                              row_h);
            lh_ui_label_t lbl;
            lh_ui_label_init(lh_addr_of(lbl), lh_addr_of(lbl_rect), self->font, self->items[i],
                             self->text_color);
            lh_ui_label_set_align(lh_addr_of(lbl), lh_ui_align_start, lh_ui_align_center);
            lh_ui_label_paint(lh_addr_of(lbl), canvas);
        }
    }
    lh_draw_canvas_unclip(canvas);

    if (lh_ui_radio_is_active(self))
    {
        lh_draw_canvas_border(canvas, rect, 1U, self->focus_color);
    }
}

lh_bool_t
lh_ui_radio_try_handle(lh_ui_radio_t *self, const lh_input_event_t *event)
{
    lh_assert_runtime_ref(event);
    const lh_input_kind_t kind = lh_input_event_get_kind(event);
    const lh_usize_t count = lh_ui_radio_get_count(self);
    if (count == 0U)
    {
        return lh_bool_false;
    }

    const lh_sindex_t selected = lh_ui_radio_get_selected(self);

    if (kind == lh_input_kind_navigate && lh_ui_radio_is_active(self))
    {
        const lh_s32_t dy = lh_input_event_get_dy(event);
        const lh_s32_t dx = lh_input_event_get_dx(event);
        const lh_s32_t delta = (dy != 0) ? dy : dx;
        if (delta == 0)
        {
            return lh_bool_false;
        }
        lh_ui_radio_set_selected(self, selected + ((delta > 0) ? 1 : -1));
        const lh_sindex_t next = lh_ui_radio_get_selected(self);
        if (next != selected)
        {
            if (lh_null_ne(lh_ptr_rcast(lh_void, self->change_fn)))
            {
                self->change_fn(self, lh_cast_static(lh_usize_t, next), self->change_context);
            }
            return lh_bool_true;
        }
        return lh_bool_false;
    }

    if (kind != lh_input_kind_click)
    {
        return lh_bool_false;
    }

    const lh_math_rect_t *rect = lh_ui_radio_get_rect(self);
    lh_math_point_t pt;
    lh_math_point_init(lh_addr_of(pt), lh_input_coord_to_int(lh_input_event_get_x(event)),
                       lh_input_coord_to_int(lh_input_event_get_y(event)));
    if (!lh_math_rect_contains_point(rect, pt))
    {
        return lh_bool_false;
    }

    const lh_math_scalar_t rel_y = lh_math_point_get_y(lh_addr_of(pt)) - lh_math_rect_get_y(rect);
    const lh_sindex_t idx = lh_cast_static(lh_sindex_t, rel_y / lh_ui_radio_get_row_height(self));
    if (idx < 0 || lh_cast_static(lh_usize_t, idx) >= count || idx == selected)
    {
        return lh_bool_false;
    }

    lh_ui_radio_set_selected(self, idx);
    if (lh_null_ne(lh_ptr_rcast(lh_void, self->change_fn)))
    {
        self->change_fn(self, lh_cast_static(lh_usize_t, idx), self->change_context);
    }
    return lh_bool_true;
}

const lh_math_rect_t *
lh_ui_radio_widget_get_rect(const lh_ptr instance)
{
    return lh_ui_radio_get_rect(lh_cast_static(const lh_ui_radio_t *, instance));
}

lh_void
lh_ui_radio_widget_measure(const lh_ptr instance, const lh_math_size_t *available,
                           lh_math_size_t *out_desired)
{
    lh_ui_radio_measure(lh_cast_static(const lh_ui_radio_t *, instance), available, out_desired);
}

lh_void
lh_ui_radio_widget_arrange(lh_ptr instance, const lh_math_rect_t *rect)
{
    lh_ui_radio_set_rect(lh_cast_static(lh_ui_radio_t *, instance), rect);
}

lh_void
lh_ui_radio_widget_paint(const lh_ptr instance, lh_draw_canvas_t *canvas)
{
    lh_ui_radio_paint(lh_cast_static(const lh_ui_radio_t *, instance), canvas);
}

lh_bool_t
lh_ui_radio_widget_try_handle(lh_ptr instance, const lh_input_event_t *event)
{
    return lh_ui_radio_try_handle(lh_cast_static(lh_ui_radio_t *, instance), event);
}

lh_void
lh_ui_radio_widget_set_active(lh_ptr instance, lh_bool_t active)
{
    lh_ui_radio_set_active(lh_cast_static(lh_ui_radio_t *, instance), active);
}

static const lh_ui_widget_api_t lh_ui_radio_widget_api = {
    lh_ui_radio_widget_get_rect, lh_ui_radio_widget_measure,    lh_ui_radio_widget_arrange,
    lh_ui_radio_widget_paint,    lh_ui_radio_widget_try_handle, lh_ui_radio_widget_set_active};

const lh_ui_widget_api_t *
lh_ui_radio_get_widget_api(void)
{
    return lh_addr_of(lh_ui_radio_widget_api);
}
