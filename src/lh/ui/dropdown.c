/**
 * @file dropdown.c
 * @brief An OS-free dropdown selector widget.
 */

#include <lh/ui/dropdown.h>

#include <lh/core/assert/runtime.h>
#include <lh/ui/label.h>

const lh_math_rect_t *
lh_ui_dropdown_get_rect(const lh_ui_dropdown_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->rect);
}

lh_void
lh_ui_dropdown_set_rect(lh_ui_dropdown_t *self, const lh_math_rect_t *rect)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(rect);
    self->rect = *rect;
}

lh_usize_t
lh_ui_dropdown_get_count(const lh_ui_dropdown_t *self)
{
    lh_assert_runtime_ref(self);
    return self->count;
}

lh_sindex_t
lh_ui_dropdown_get_selected(const lh_ui_dropdown_t *self)
{
    lh_assert_runtime_ref(self);
    return self->selected;
}

lh_void
lh_ui_dropdown_set_selected(lh_ui_dropdown_t *self, lh_sindex_t index)
{
    lh_assert_runtime_ref(self);
    const lh_usize_t count = lh_ui_dropdown_get_count(self);
    if (count == 0U || index < 0)
    {
        self->selected = (count == 0U) ? -1 : 0;
        return;
    }
    const lh_sindex_t max_idx = lh_cast_static(lh_sindex_t, count - 1U);
    self->selected = lh_math_clamp(index, 0, max_idx);
}

lh_bool_t
lh_ui_dropdown_is_open(const lh_ui_dropdown_t *self)
{
    lh_assert_runtime_ref(self);
    return self->open;
}

lh_void
lh_ui_dropdown_set_open(lh_ui_dropdown_t *self, lh_bool_t open)
{
    lh_assert_runtime_ref(self);
    self->open = open;
    if (!open)
    {
        self->hovered = -1;
    }
}

lh_bool_t
lh_ui_dropdown_is_active(const lh_ui_dropdown_t *self)
{
    lh_assert_runtime_ref(self);
    return self->active;
}

lh_void
lh_ui_dropdown_set_active(lh_ui_dropdown_t *self, lh_bool_t active)
{
    lh_assert_runtime_ref(self);
    self->active = active;
}

lh_void
lh_ui_dropdown_set_row_height(lh_ui_dropdown_t *self, lh_math_scalar_t row_height)
{
    lh_assert_runtime_ref(self);
    self->row_height = lh_math_max(1, row_height);
}

lh_void
lh_ui_dropdown_set_colors(lh_ui_dropdown_t *self, lh_u32_t bg_color, lh_u32_t popup_color,
                          lh_u32_t hover_color, lh_u32_t selected_color, lh_u32_t border_color,
                          lh_u32_t text_color, lh_u32_t focus_color)
{
    lh_assert_runtime_ref(self);
    self->bg_color = bg_color;
    self->popup_color = popup_color;
    self->hover_color = hover_color;
    self->selected_color = selected_color;
    self->border_color = border_color;
    self->text_color = text_color;
    self->focus_color = focus_color;
}

lh_void
lh_ui_dropdown_set_on_change(lh_ui_dropdown_t *self, lh_ui_dropdown_change_fn_ptr fn,
                             lh_ptr context)
{
    lh_assert_runtime_ref(self);
    self->change_fn = fn;
    self->change_context = context;
}

lh_void
lh_ui_dropdown_init(lh_ui_dropdown_t *self, const lh_math_rect_t *rect, const lh_str_view_t *items,
                    lh_usize_t count, const lh_font_t *font)
{
    lh_assert_runtime_ref(self);
    lh_ui_dropdown_set_rect(self, rect);
    self->items = items;
    self->count = count;
    self->selected = (count > 0U) ? 0 : -1;
    self->hovered = -1;
    lh_ui_dropdown_set_row_height(self, lh_math_max(16, lh_math_rect_get_height(rect)));
    lh_ui_dropdown_set_open(self, lh_bool_false);
    lh_ui_dropdown_set_active(self, lh_bool_false);
    self->font = font;
    lh_ui_dropdown_set_colors(self, 0x1E2A36FFU, 0x18222DFFU, 0x2E4257FFU, 0x3A6899FFU, 0x4A5B6DFFU,
                              0xF0F4F8FFU, 0x7AB8FFFFU);
    lh_ui_dropdown_set_on_change(self, lh_null, lh_null);
}

lh_void
lh_ui_dropdown_paint(const lh_ui_dropdown_t *self, lh_draw_canvas_t *canvas)
{
    const lh_math_rect_t *rect = lh_ui_dropdown_get_rect(self);
    const lh_math_scalar_t x = lh_math_rect_get_x(rect);
    const lh_math_scalar_t y = lh_math_rect_get_y(rect);
    const lh_math_scalar_t w = lh_math_rect_get_width(rect);
    const lh_math_scalar_t h = lh_math_rect_get_height(rect);
    if (w <= 0 || h <= 0)
    {
        return;
    }

    lh_draw_canvas_fill_rect(canvas, rect, self->bg_color);

    const lh_sindex_t selected = lh_ui_dropdown_get_selected(self);
    const lh_usize_t count = lh_ui_dropdown_get_count(self);
    if (lh_null_ne(self->font) && lh_null_ne(self->items) && selected >= 0 &&
        lh_cast_static(lh_usize_t, selected) < count && w > 20)
    {
        lh_math_rect_t lbl_r;
        lh_math_rect_init(lh_addr_of(lbl_r), x + 6, y, w - 20, h);
        lh_ui_label_t lbl;
        lh_ui_label_init(lh_addr_of(lbl), lh_addr_of(lbl_r), self->font, self->items[selected],
                         self->text_color);
        lh_ui_label_set_align(lh_addr_of(lbl), lh_ui_align_start, lh_ui_align_center);
        lh_draw_canvas_clip(canvas, lh_addr_of(lbl_r));
        lh_ui_label_paint(lh_addr_of(lbl), canvas);
        lh_draw_canvas_unclip(canvas);
    }

    const lh_math_scalar_t arrow_w = lh_math_min(8, lh_math_max(4, w / 8));
    const lh_math_scalar_t arrow_x = x + w - arrow_w - 6;
    const lh_math_scalar_t arrow_y = y + h / 2 - 1;
    if (arrow_x > x)
    {
        lh_math_rect_t bar;
        lh_math_rect_init(lh_addr_of(bar), arrow_x, arrow_y, arrow_w, 2);
        lh_draw_canvas_fill_rect(canvas, lh_addr_of(bar), self->text_color);
    }

    lh_draw_canvas_border(canvas, rect, lh_ui_dropdown_is_active(self) ? 2U : 1U,
                          lh_ui_dropdown_is_active(self) ? self->focus_color : self->border_color);

    if (!lh_ui_dropdown_is_open(self) || count == 0U)
    {
        return;
    }

    const lh_math_scalar_t row_h = self->row_height;
    const lh_math_scalar_t pop_h = lh_cast_static(lh_math_scalar_t, count) * row_h;
    lh_math_rect_t pop_rect;
    lh_math_rect_init(lh_addr_of(pop_rect), x, y + h, w, pop_h);
    lh_draw_canvas_fill_rect(canvas, lh_addr_of(pop_rect), self->popup_color);

    for (lh_usize_t i = 0U; i < count; ++i)
    {
        lh_math_rect_t row_r;
        lh_math_rect_init(lh_addr_of(row_r), x, y + h + lh_cast_static(lh_math_scalar_t, i) * row_h,
                          w, row_h);
        if (lh_cast_static(lh_sindex_t, i) == selected)
        {
            lh_draw_canvas_fill_rect(canvas, lh_addr_of(row_r), self->selected_color);
        }
        else if (lh_cast_static(lh_sindex_t, i) == self->hovered)
        {
            lh_draw_canvas_fill_rect(canvas, lh_addr_of(row_r), self->hover_color);
        }

        if (lh_null_ne(self->font) && lh_null_ne(self->items) && w > 12)
        {
            lh_math_rect_t lbl_r;
            lh_math_rect_init(lh_addr_of(lbl_r), x + 6, lh_math_rect_get_y(lh_addr_of(row_r)),
                              w - 12, row_h);
            lh_ui_label_t lbl;
            lh_ui_label_init(lh_addr_of(lbl), lh_addr_of(lbl_r), self->font, self->items[i],
                             self->text_color);
            lh_ui_label_set_align(lh_addr_of(lbl), lh_ui_align_start, lh_ui_align_center);
            lh_draw_canvas_clip(canvas, lh_addr_of(lbl_r));
            lh_ui_label_paint(lh_addr_of(lbl), canvas);
            lh_draw_canvas_unclip(canvas);
        }
    }
    lh_draw_canvas_border(canvas, lh_addr_of(pop_rect), 1U, self->border_color);
}

lh_bool_t
lh_ui_dropdown_try_handle(lh_ui_dropdown_t *self, const lh_input_event_t *event)
{
    lh_assert_runtime_ref(event);
    const lh_input_kind_t kind = lh_input_event_get_kind(event);
    const lh_usize_t count = lh_ui_dropdown_get_count(self);
    const lh_sindex_t selected = lh_ui_dropdown_get_selected(self);

    if (kind == lh_input_kind_activate && lh_ui_dropdown_is_active(self))
    {
        lh_ui_dropdown_set_open(self, !lh_ui_dropdown_is_open(self));
        return lh_bool_true;
    }

    if (kind == lh_input_kind_navigate && lh_ui_dropdown_is_active(self) && count > 0U)
    {
        const lh_s32_t dy = lh_input_event_get_dy(event);
        const lh_s32_t dx = lh_input_event_get_dx(event);
        const lh_s32_t delta = (dy != 0) ? dy : dx;
        if (delta == 0)
        {
            return lh_bool_false;
        }
        lh_ui_dropdown_set_selected(self, selected + ((delta > 0) ? 1 : -1));
        const lh_sindex_t next = lh_ui_dropdown_get_selected(self);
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

    if (kind != lh_input_kind_click && kind != lh_input_kind_pointer_move)
    {
        return lh_bool_false;
    }

    const lh_math_rect_t *rect = lh_ui_dropdown_get_rect(self);
    lh_math_point_t pt;
    lh_math_point_init(lh_addr_of(pt), lh_input_coord_to_int(lh_input_event_get_x(event)),
                       lh_input_coord_to_int(lh_input_event_get_y(event)));
    const lh_bool_t in_header = lh_math_rect_contains_point(rect, pt);

    if (kind == lh_input_kind_click && in_header)
    {
        lh_ui_dropdown_set_open(self, !lh_ui_dropdown_is_open(self));
        return lh_bool_true;
    }

    if (!lh_ui_dropdown_is_open(self) || count == 0U)
    {
        return lh_bool_false;
    }

    const lh_math_scalar_t row_h = self->row_height;
    lh_math_rect_t pop_rect;
    lh_math_rect_init(lh_addr_of(pop_rect), lh_math_rect_get_x(rect),
                      lh_math_rect_get_y(rect) + lh_math_rect_get_height(rect),
                      lh_math_rect_get_width(rect),
                      lh_cast_static(lh_math_scalar_t, count) * row_h);
    const lh_bool_t in_popup = lh_math_rect_contains_point(lh_addr_of(pop_rect), pt);

    if (kind == lh_input_kind_pointer_move)
    {
        const lh_sindex_t next_hov =
            in_popup ? lh_cast_static(lh_sindex_t, (lh_math_point_get_y(lh_addr_of(pt)) -
                                                    lh_math_rect_get_y(lh_addr_of(pop_rect))) /
                                                       row_h)
                     : -1;
        if (next_hov != self->hovered)
        {
            self->hovered = next_hov;
            return lh_bool_true;
        }
        return lh_bool_false;
    }

    /* Click while open: either select popup option or close popup. */
    if (in_popup)
    {
        const lh_sindex_t idx =
            lh_cast_static(lh_sindex_t, (lh_math_point_get_y(lh_addr_of(pt)) -
                                         lh_math_rect_get_y(lh_addr_of(pop_rect))) /
                                            row_h);
        lh_ui_dropdown_set_open(self, lh_bool_false);
        if (idx >= 0 && lh_cast_static(lh_usize_t, idx) < count && idx != selected)
        {
            lh_ui_dropdown_set_selected(self, idx);
            if (lh_null_ne(lh_ptr_rcast(lh_void, self->change_fn)))
            {
                self->change_fn(self, lh_cast_static(lh_usize_t, idx), self->change_context);
            }
        }
        return lh_bool_true;
    }

    lh_ui_dropdown_set_open(self, lh_bool_false);
    return lh_bool_true;
}

const lh_math_rect_t *
lh_ui_dropdown_widget_get_rect(const lh_ptr instance)
{
    return lh_ui_dropdown_get_rect(lh_cast_static(const lh_ui_dropdown_t *, instance));
}

lh_void
lh_ui_dropdown_widget_arrange(lh_ptr instance, const lh_math_rect_t *rect)
{
    lh_ui_dropdown_set_rect(lh_cast_static(lh_ui_dropdown_t *, instance), rect);
}

lh_void
lh_ui_dropdown_widget_paint(const lh_ptr instance, lh_draw_canvas_t *canvas)
{
    lh_ui_dropdown_paint(lh_cast_static(const lh_ui_dropdown_t *, instance), canvas);
}

lh_bool_t
lh_ui_dropdown_widget_try_handle(lh_ptr instance, const lh_input_event_t *event)
{
    return lh_ui_dropdown_try_handle(lh_cast_static(lh_ui_dropdown_t *, instance), event);
}

lh_void
lh_ui_dropdown_widget_set_active(lh_ptr instance, lh_bool_t active)
{
    lh_ui_dropdown_set_active(lh_cast_static(lh_ui_dropdown_t *, instance), active);
}

static const lh_ui_widget_api_t lh_ui_dropdown_widget_api = {
    lh_ui_dropdown_widget_get_rect,   lh_null,
    lh_ui_dropdown_widget_arrange,    lh_ui_dropdown_widget_paint,
    lh_ui_dropdown_widget_try_handle, lh_ui_dropdown_widget_set_active};

const lh_ui_widget_api_t *
lh_ui_dropdown_get_widget_api(void)
{
    return lh_addr_of(lh_ui_dropdown_widget_api);
}
