/**
 * @file toggle.c
 * @brief An OS-free UI switch/toggle control.
 */

#include <lh/ui/toggle.h>

#include <lh/core/assert/runtime.h>

const lh_math_rect_t *
lh_ui_toggle_get_rect(const lh_ui_toggle_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->rect);
}

lh_void
lh_ui_toggle_set_rect(lh_ui_toggle_t *self, const lh_math_rect_t *rect)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(rect);
    self->rect = *rect;
}

lh_bool_t
lh_ui_toggle_is_checked(const lh_ui_toggle_t *self)
{
    lh_assert_runtime_ref(self);
    return self->checked;
}

lh_void
lh_ui_toggle_set_checked(lh_ui_toggle_t *self, lh_bool_t checked)
{
    lh_assert_runtime_ref(self);
    self->checked = checked;
}

lh_bool_t
lh_ui_toggle_is_hovered(const lh_ui_toggle_t *self)
{
    lh_assert_runtime_ref(self);
    return self->hovered;
}

lh_void
lh_ui_toggle_set_hovered(lh_ui_toggle_t *self, lh_bool_t hovered)
{
    lh_assert_runtime_ref(self);
    self->hovered = hovered;
}

lh_bool_t
lh_ui_toggle_is_active(const lh_ui_toggle_t *self)
{
    lh_assert_runtime_ref(self);
    return self->active;
}

lh_void
lh_ui_toggle_set_active(lh_ui_toggle_t *self, lh_bool_t active)
{
    lh_assert_runtime_ref(self);
    self->active = active;
}

lh_u32_t
lh_ui_toggle_get_off_color(const lh_ui_toggle_t *self)
{
    lh_assert_runtime_ref(self);
    return self->off_color;
}

lh_u32_t
lh_ui_toggle_get_on_color(const lh_ui_toggle_t *self)
{
    lh_assert_runtime_ref(self);
    return self->on_color;
}

lh_u32_t
lh_ui_toggle_get_thumb_color(const lh_ui_toggle_t *self)
{
    lh_assert_runtime_ref(self);
    return self->thumb_color;
}

lh_u32_t
lh_ui_toggle_get_border_color(const lh_ui_toggle_t *self)
{
    lh_assert_runtime_ref(self);
    return self->border_color;
}

lh_u32_t
lh_ui_toggle_get_focus_color(const lh_ui_toggle_t *self)
{
    lh_assert_runtime_ref(self);
    return self->focus_color;
}

lh_void
lh_ui_toggle_set_colors(lh_ui_toggle_t *self, lh_u32_t off_color, lh_u32_t on_color,
                        lh_u32_t thumb_color, lh_u32_t border_color)
{
    lh_assert_runtime_ref(self);
    self->off_color = off_color;
    self->on_color = on_color;
    self->thumb_color = thumb_color;
    self->border_color = border_color;
}

lh_void
lh_ui_toggle_set_focus_color(lh_ui_toggle_t *self, lh_u32_t focus_color)
{
    lh_assert_runtime_ref(self);
    self->focus_color = focus_color;
}

lh_u16_t
lh_ui_toggle_get_corner_radius(const lh_ui_toggle_t *self)
{
    lh_assert_runtime_ref(self);
    return self->corner_radius;
}

lh_void
lh_ui_toggle_set_corner_radius(lh_ui_toggle_t *self, lh_u16_t radius)
{
    lh_assert_runtime_ref(self);
    self->corner_radius = radius;
}

lh_ui_toggle_change_fn_ptr
lh_ui_toggle_get_on_change(const lh_ui_toggle_t *self)
{
    lh_assert_runtime_ref(self);
    return self->change_fn;
}

lh_ptr
lh_ui_toggle_get_change_context(const lh_ui_toggle_t *self)
{
    lh_assert_runtime_ref(self);
    return self->change_context;
}

lh_void
lh_ui_toggle_set_on_change(lh_ui_toggle_t *self, lh_ui_toggle_change_fn_ptr fn, lh_ptr context)
{
    lh_assert_runtime_ref(self);
    self->change_fn = fn;
    self->change_context = context;
}

lh_void
lh_ui_toggle_init(lh_ui_toggle_t *self, const lh_math_rect_t *rect, lh_bool_t checked)
{
    lh_ui_toggle_set_rect(self, rect);
    lh_ui_toggle_set_checked(self, checked);
    lh_ui_toggle_set_hovered(self, lh_bool_false);
    lh_ui_toggle_set_active(self, lh_bool_false);
    lh_ui_toggle_set_colors(self, 0x3A4552FFU, 0x2F855AFFU, 0xF0F4F8FFU, 0x627282FFU);
    lh_ui_toggle_set_focus_color(self, 0xFFFFFFFFU);
    lh_ui_toggle_set_corner_radius(self, 0U);
    lh_ui_toggle_set_on_change(self, lh_null, lh_null);
}

lh_void
lh_ui_toggle_paint(const lh_ui_toggle_t *self, lh_draw_canvas_t *canvas)
{
    const lh_math_rect_t *rect = lh_ui_toggle_get_rect(self);
    const lh_bool_t checked = lh_ui_toggle_is_checked(self);
    const lh_u32_t track_color =
        checked ? lh_ui_toggle_get_on_color(self) : lh_ui_toggle_get_off_color(self);
    const lh_u16_t radius = lh_ui_toggle_get_corner_radius(self);

    const lh_bool_t active = lh_ui_toggle_is_active(self);
    const lh_u32_t outline_color =
        active ? lh_ui_toggle_get_focus_color(self) : lh_ui_toggle_get_border_color(self);
    const lh_math_scalar_t bw = active ? 2 : 1;

    if (radius > 0U)
    {
        lh_draw_canvas_fill_round(canvas, rect, radius, outline_color);
        const lh_math_scalar_t iw = lh_math_rect_get_width(rect) - bw * 2;
        const lh_math_scalar_t ih = lh_math_rect_get_height(rect) - bw * 2;
        if (iw > 0 && ih > 0)
        {
            lh_math_rect_t inner;
            lh_math_rect_init(lh_addr_of(inner), lh_math_rect_get_x(rect) + bw,
                              lh_math_rect_get_y(rect) + bw, iw, ih);
            const lh_u16_t inner_r = (radius > lh_cast_static(lh_u16_t, bw))
                                         ? lh_cast_static(lh_u16_t, radius - bw)
                                         : 1U;
            lh_draw_canvas_fill_round(canvas, lh_addr_of(inner), inner_r, track_color);
        }
    }
    else
    {
        lh_draw_canvas_fill_rect(canvas, rect, track_color);
        lh_draw_canvas_border(canvas, rect, lh_cast_static(lh_u16_t, bw), outline_color);
    }

    const lh_math_scalar_t w = lh_math_rect_get_width(rect);
    const lh_math_scalar_t h = lh_math_rect_get_height(rect);
    const lh_math_scalar_t pad = lh_math_max(2, h / 6);
    const lh_math_scalar_t thumb_size = lh_math_max(1, h - pad * 2);
    if (w <= pad * 2)
    {
        return;
    }

    const lh_math_scalar_t x = lh_math_rect_get_x(rect);
    const lh_math_scalar_t y = lh_math_rect_get_y(rect);
    const lh_math_scalar_t thumb_x =
        checked ? lh_math_max(x + pad, x + w - pad - thumb_size) : (x + pad);
    const lh_math_scalar_t thumb_w = lh_math_min(thumb_size, w - pad * 2);

    lh_math_rect_t thumb_rect;
    lh_math_rect_init(lh_addr_of(thumb_rect), thumb_x, y + pad, thumb_w, thumb_size);
    if (radius > 0U)
    {
        const lh_u16_t thumb_radius =
            (radius > lh_cast_static(lh_u16_t, pad)) ? lh_cast_static(lh_u16_t, radius - pad) : 1U;
        lh_draw_canvas_fill_round(canvas, lh_addr_of(thumb_rect), thumb_radius,
                                  lh_ui_toggle_get_thumb_color(self));
    }
    else
    {
        lh_draw_canvas_fill_rect(canvas, lh_addr_of(thumb_rect),
                                 lh_ui_toggle_get_thumb_color(self));
    }
}

lh_bool_t
lh_ui_toggle_try_handle(lh_ui_toggle_t *self, const lh_input_event_t *event)
{
    lh_assert_runtime_ref(event);
    const lh_input_kind_t kind = lh_input_event_get_kind(event);

    if (kind == lh_input_kind_activate)
    {
        if (!lh_ui_toggle_is_active(self))
        {
            return lh_bool_false;
        }
        const lh_bool_t next = !lh_ui_toggle_is_checked(self);
        lh_ui_toggle_set_checked(self, next);
        lh_ui_toggle_change_fn_ptr fn = lh_ui_toggle_get_on_change(self);
        if (lh_null_ne(lh_ptr_rcast(lh_void, fn)))
        {
            fn(self, next, lh_ui_toggle_get_change_context(self));
        }
        return lh_bool_true;
    }

    if (kind == lh_input_kind_pointer_leave || kind == lh_input_kind_pointer_cancel)
    {
        if (!lh_ui_toggle_is_hovered(self))
        {
            return lh_bool_false;
        }
        lh_ui_toggle_set_hovered(self, lh_bool_false);
        return lh_bool_true;
    }

    if (kind != lh_input_kind_click && kind != lh_input_kind_pointer_move &&
        kind != lh_input_kind_pointer_enter)
    {
        return lh_bool_false;
    }

    lh_math_point_t point;
    lh_math_point_init(lh_addr_of(point), lh_input_coord_to_int(lh_input_event_get_x(event)),
                       lh_input_coord_to_int(lh_input_event_get_y(event)));
    const lh_bool_t inside = lh_math_rect_contains_point(lh_ui_toggle_get_rect(self), point);

    if (kind == lh_input_kind_click)
    {
        if (!inside)
        {
            return lh_bool_false;
        }
        const lh_bool_t next = !lh_ui_toggle_is_checked(self);
        lh_ui_toggle_set_checked(self, next);
        lh_ui_toggle_change_fn_ptr fn = lh_ui_toggle_get_on_change(self);
        if (lh_null_ne(lh_ptr_rcast(lh_void, fn)))
        {
            fn(self, next, lh_ui_toggle_get_change_context(self));
        }
        return lh_bool_true;
    }

    const lh_bool_t was_hovered = lh_ui_toggle_is_hovered(self);
    if (was_hovered == inside)
    {
        return lh_bool_false;
    }
    lh_ui_toggle_set_hovered(self, inside);
    return lh_bool_true;
}

const lh_math_rect_t *
lh_ui_toggle_widget_get_rect(const lh_ptr instance)
{
    return lh_ui_toggle_get_rect(lh_cast_static(const lh_ui_toggle_t *, instance));
}

lh_void
lh_ui_toggle_widget_arrange(lh_ptr instance, const lh_math_rect_t *rect)
{
    lh_ui_toggle_set_rect(lh_cast_static(lh_ui_toggle_t *, instance), rect);
}

lh_void
lh_ui_toggle_widget_paint(const lh_ptr instance, lh_draw_canvas_t *canvas)
{
    lh_ui_toggle_paint(lh_cast_static(const lh_ui_toggle_t *, instance), canvas);
}

lh_bool_t
lh_ui_toggle_widget_try_handle(lh_ptr instance, const lh_input_event_t *event)
{
    return lh_ui_toggle_try_handle(lh_cast_static(lh_ui_toggle_t *, instance), event);
}

lh_void
lh_ui_toggle_widget_set_active(lh_ptr instance, lh_bool_t active)
{
    lh_ui_toggle_set_active(lh_cast_static(lh_ui_toggle_t *, instance), active);
}

static const lh_ui_widget_api_t lh_ui_toggle_widget_api = {
    lh_ui_toggle_widget_get_rect,   lh_null,
    lh_ui_toggle_widget_arrange,    lh_ui_toggle_widget_paint,
    lh_ui_toggle_widget_try_handle, lh_ui_toggle_widget_set_active};

const lh_ui_widget_api_t *
lh_ui_toggle_get_widget_api(void)
{
    return lh_addr_of(lh_ui_toggle_widget_api);
}
