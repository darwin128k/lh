/**
 * @file checkbox.c
 * @brief An OS-free UI checkbox widget with optional label.
 */

#include <lh/ui/checkbox.h>

#include <lh/core/assert/runtime.h>
#include <lh/ui/label.h>

const lh_math_rect_t *
lh_ui_checkbox_get_rect(const lh_ui_checkbox_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->rect);
}

lh_void
lh_ui_checkbox_set_rect(lh_ui_checkbox_t *self, const lh_math_rect_t *rect)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(rect);
    self->rect = *rect;
}

lh_bool_t
lh_ui_checkbox_is_checked(const lh_ui_checkbox_t *self)
{
    lh_assert_runtime_ref(self);
    return self->checked;
}

lh_void
lh_ui_checkbox_set_checked(lh_ui_checkbox_t *self, lh_bool_t checked)
{
    lh_assert_runtime_ref(self);
    self->checked = checked;
}

lh_bool_t
lh_ui_checkbox_is_hovered(const lh_ui_checkbox_t *self)
{
    lh_assert_runtime_ref(self);
    return self->hovered;
}

lh_void
lh_ui_checkbox_set_hovered(lh_ui_checkbox_t *self, lh_bool_t hovered)
{
    lh_assert_runtime_ref(self);
    self->hovered = hovered;
}

lh_bool_t
lh_ui_checkbox_is_active(const lh_ui_checkbox_t *self)
{
    lh_assert_runtime_ref(self);
    return self->active;
}

lh_void
lh_ui_checkbox_set_active(lh_ui_checkbox_t *self, lh_bool_t active)
{
    lh_assert_runtime_ref(self);
    self->active = active;
}

lh_void
lh_ui_checkbox_set_label(lh_ui_checkbox_t *self, const lh_font_t *font, lh_str_view_t text)
{
    lh_assert_runtime_ref(self);
    self->font = font;
    self->text = text;
}

lh_void
lh_ui_checkbox_set_colors(lh_ui_checkbox_t *self, lh_u32_t box_color, lh_u32_t check_color,
                          lh_u32_t border_color, lh_u32_t text_color, lh_u32_t focus_color)
{
    lh_assert_runtime_ref(self);
    self->box_color = box_color;
    self->check_color = check_color;
    self->border_color = border_color;
    self->text_color = text_color;
    self->focus_color = focus_color;
}

lh_void
lh_ui_checkbox_set_on_change(lh_ui_checkbox_t *self, lh_ui_checkbox_change_fn_ptr fn,
                             lh_ptr context)
{
    lh_assert_runtime_ref(self);
    self->change_fn = fn;
    self->change_context = context;
}

lh_void
lh_ui_checkbox_init(lh_ui_checkbox_t *self, const lh_math_rect_t *rect, lh_bool_t checked,
                    const lh_font_t *font, lh_str_view_t text)
{
    lh_ui_checkbox_set_rect(self, rect);
    lh_ui_checkbox_set_checked(self, checked);
    lh_ui_checkbox_set_hovered(self, lh_bool_false);
    lh_ui_checkbox_set_active(self, lh_bool_false);
    lh_ui_checkbox_set_label(self, font, text);
    lh_ui_checkbox_set_colors(self, 0x1E2A36FFU, 0x3A8855FFU, 0x627282FFU, 0xF0F4F8FFU,
                              0x7AB8FFFFU);
    lh_ui_checkbox_set_on_change(self, lh_null, lh_null);
}

lh_void
lh_ui_checkbox_paint(const lh_ui_checkbox_t *self, lh_draw_canvas_t *canvas)
{
    const lh_math_rect_t *rect = lh_ui_checkbox_get_rect(self);
    const lh_math_scalar_t x = lh_math_rect_get_x(rect);
    const lh_math_scalar_t y = lh_math_rect_get_y(rect);
    const lh_math_scalar_t w = lh_math_rect_get_width(rect);
    const lh_math_scalar_t h = lh_math_rect_get_height(rect);
    if (w <= 0 || h <= 0)
    {
        return;
    }

    const lh_math_scalar_t box_size = lh_math_min(w, lh_math_clamp(h - 4, 8, h));
    const lh_math_scalar_t box_y = y + (h - box_size) / 2;
    lh_math_rect_t box_rect;
    lh_math_rect_init(lh_addr_of(box_rect), x, box_y, box_size, box_size);
    lh_draw_canvas_fill_rect(canvas, lh_addr_of(box_rect), self->box_color);
    lh_draw_canvas_border(canvas, lh_addr_of(box_rect), 1U,
                          lh_ui_checkbox_is_active(self) ? self->focus_color : self->border_color);

    if (lh_ui_checkbox_is_checked(self))
    {
        const lh_math_scalar_t pad = lh_math_max(2, box_size / 4);
        const lh_math_scalar_t inner_size = lh_math_max(1, box_size - pad * 2);
        lh_math_rect_t mark;
        lh_math_rect_init(lh_addr_of(mark), x + pad, box_y + pad, inner_size, inner_size);
        lh_draw_canvas_fill_rect(canvas, lh_addr_of(mark), self->check_color);
    }

    if (lh_null_ne(self->font) && lh_str_view_get_size(lh_addr_of(self->text)) > 0U &&
        w > box_size + 6)
    {
        lh_math_rect_t lbl_rect;
        lh_math_rect_init(lh_addr_of(lbl_rect), x + box_size + 6, y, w - (box_size + 6), h);
        lh_ui_label_t lbl;
        lh_ui_label_init(lh_addr_of(lbl), lh_addr_of(lbl_rect), self->font, self->text,
                         self->text_color);
        lh_ui_label_set_align(lh_addr_of(lbl), lh_ui_align_start, lh_ui_align_center);
        lh_draw_canvas_clip(canvas, rect);
        lh_ui_label_paint(lh_addr_of(lbl), canvas);
        lh_draw_canvas_unclip(canvas);
    }
}

lh_bool_t
lh_ui_checkbox_try_handle(lh_ui_checkbox_t *self, const lh_input_event_t *event)
{
    lh_assert_runtime_ref(event);
    const lh_input_kind_t kind = lh_input_event_get_kind(event);

    if (kind == lh_input_kind_activate)
    {
        if (!lh_ui_checkbox_is_active(self))
        {
            return lh_bool_false;
        }
        const lh_bool_t next = !lh_ui_checkbox_is_checked(self);
        lh_ui_checkbox_set_checked(self, next);
        if (lh_null_ne(lh_ptr_rcast(lh_void, self->change_fn)))
        {
            self->change_fn(self, next, self->change_context);
        }
        return lh_bool_true;
    }

    if (kind == lh_input_kind_pointer_leave || kind == lh_input_kind_pointer_cancel)
    {
        if (!lh_ui_checkbox_is_hovered(self))
        {
            return lh_bool_false;
        }
        lh_ui_checkbox_set_hovered(self, lh_bool_false);
        return lh_bool_true;
    }

    if (kind != lh_input_kind_click && kind != lh_input_kind_pointer_move &&
        kind != lh_input_kind_pointer_enter)
    {
        return lh_bool_false;
    }

    lh_math_point_t pt;
    lh_math_point_init(lh_addr_of(pt), lh_input_coord_to_int(lh_input_event_get_x(event)),
                       lh_input_coord_to_int(lh_input_event_get_y(event)));
    const lh_bool_t inside = lh_math_rect_contains_point(lh_ui_checkbox_get_rect(self), pt);

    if (kind == lh_input_kind_click)
    {
        if (!inside)
        {
            return lh_bool_false;
        }
        const lh_bool_t next = !lh_ui_checkbox_is_checked(self);
        lh_ui_checkbox_set_checked(self, next);
        if (lh_null_ne(lh_ptr_rcast(lh_void, self->change_fn)))
        {
            self->change_fn(self, next, self->change_context);
        }
        return lh_bool_true;
    }

    const lh_bool_t was_hovered = lh_ui_checkbox_is_hovered(self);
    if (was_hovered == inside)
    {
        return lh_bool_false;
    }
    lh_ui_checkbox_set_hovered(self, inside);
    return lh_bool_true;
}

const lh_math_rect_t *
lh_ui_checkbox_widget_get_rect(const lh_ptr instance)
{
    return lh_ui_checkbox_get_rect(lh_cast_static(const lh_ui_checkbox_t *, instance));
}

lh_void
lh_ui_checkbox_widget_arrange(lh_ptr instance, const lh_math_rect_t *rect)
{
    lh_ui_checkbox_set_rect(lh_cast_static(lh_ui_checkbox_t *, instance), rect);
}

lh_void
lh_ui_checkbox_widget_paint(const lh_ptr instance, lh_draw_canvas_t *canvas)
{
    lh_ui_checkbox_paint(lh_cast_static(const lh_ui_checkbox_t *, instance), canvas);
}

lh_bool_t
lh_ui_checkbox_widget_try_handle(lh_ptr instance, const lh_input_event_t *event)
{
    return lh_ui_checkbox_try_handle(lh_cast_static(lh_ui_checkbox_t *, instance), event);
}

lh_void
lh_ui_checkbox_widget_set_active(lh_ptr instance, lh_bool_t active)
{
    lh_ui_checkbox_set_active(lh_cast_static(lh_ui_checkbox_t *, instance), active);
}

static const lh_ui_widget_api_t lh_ui_checkbox_widget_api = {
    lh_ui_checkbox_widget_get_rect,   lh_null,
    lh_ui_checkbox_widget_arrange,    lh_ui_checkbox_widget_paint,
    lh_ui_checkbox_widget_try_handle, lh_ui_checkbox_widget_set_active};

const lh_ui_widget_api_t *
lh_ui_checkbox_get_widget_api(void)
{
    return lh_addr_of(lh_ui_checkbox_widget_api);
}
