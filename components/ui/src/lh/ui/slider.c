/**
 * @file slider.c
 * @brief An OS-free horizontal integer slider control.
 */

#include <lh/ui/slider.h>

#include <lh/core/assert/runtime.h>

const lh_math_rect_t *
lh_ui_slider_get_rect(const lh_ui_slider_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->rect);
}

lh_void
lh_ui_slider_set_rect(lh_ui_slider_t *self, const lh_math_rect_t *rect)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(rect);
    self->rect = *rect;
}

lh_s32_t
lh_ui_slider_get_min(const lh_ui_slider_t *self)
{
    lh_assert_runtime_ref(self);
    return self->min_value;
}

lh_s32_t
lh_ui_slider_get_max(const lh_ui_slider_t *self)
{
    lh_assert_runtime_ref(self);
    return self->max_value;
}

lh_void
lh_ui_slider_set_range(lh_ui_slider_t *self, lh_s32_t min_value, lh_s32_t max_value)
{
    lh_assert_runtime_ref(self);
    self->min_value = min_value;
    self->max_value = lh_math_max(min_value, max_value);
    lh_ui_slider_set_value(self, lh_ui_slider_get_value(self));
}

lh_s32_t
lh_ui_slider_get_value(const lh_ui_slider_t *self)
{
    lh_assert_runtime_ref(self);
    return self->value;
}

lh_void
lh_ui_slider_set_value(lh_ui_slider_t *self, lh_s32_t value)
{
    lh_assert_runtime_ref(self);
    self->value = lh_math_clamp(value, lh_ui_slider_get_min(self), lh_ui_slider_get_max(self));
}

lh_s32_t
lh_ui_slider_get_step(const lh_ui_slider_t *self)
{
    lh_assert_runtime_ref(self);
    return self->step;
}

lh_void
lh_ui_slider_set_step(lh_ui_slider_t *self, lh_s32_t step)
{
    lh_assert_runtime_ref(self);
    self->step = lh_math_max(1, step);
}

lh_bool_t
lh_ui_slider_is_dragging(const lh_ui_slider_t *self)
{
    lh_assert_runtime_ref(self);
    return self->dragging;
}

lh_void
lh_ui_slider_set_dragging(lh_ui_slider_t *self, lh_bool_t dragging)
{
    lh_assert_runtime_ref(self);
    self->dragging = dragging;
}

lh_bool_t
lh_ui_slider_is_active(const lh_ui_slider_t *self)
{
    lh_assert_runtime_ref(self);
    return self->active;
}

lh_void
lh_ui_slider_set_active(lh_ui_slider_t *self, lh_bool_t active)
{
    lh_assert_runtime_ref(self);
    self->active = active;
}

lh_u32_t
lh_ui_slider_get_track_color(const lh_ui_slider_t *self)
{
    lh_assert_runtime_ref(self);
    return self->track_color;
}

lh_u32_t
lh_ui_slider_get_fill_color(const lh_ui_slider_t *self)
{
    lh_assert_runtime_ref(self);
    return self->fill_color;
}

lh_u32_t
lh_ui_slider_get_thumb_color(const lh_ui_slider_t *self)
{
    lh_assert_runtime_ref(self);
    return self->thumb_color;
}

lh_u32_t
lh_ui_slider_get_focus_color(const lh_ui_slider_t *self)
{
    lh_assert_runtime_ref(self);
    return self->focus_color;
}

lh_void
lh_ui_slider_set_colors(lh_ui_slider_t *self, lh_u32_t track_color, lh_u32_t fill_color,
                        lh_u32_t thumb_color)
{
    lh_assert_runtime_ref(self);
    self->track_color = track_color;
    self->fill_color = fill_color;
    self->thumb_color = thumb_color;
}

lh_void
lh_ui_slider_set_focus_color(lh_ui_slider_t *self, lh_u32_t focus_color)
{
    lh_assert_runtime_ref(self);
    self->focus_color = focus_color;
}

lh_ui_slider_change_fn_ptr
lh_ui_slider_get_on_change(const lh_ui_slider_t *self)
{
    lh_assert_runtime_ref(self);
    return self->change_fn;
}

lh_ptr
lh_ui_slider_get_change_context(const lh_ui_slider_t *self)
{
    lh_assert_runtime_ref(self);
    return self->change_context;
}

lh_void
lh_ui_slider_set_on_change(lh_ui_slider_t *self, lh_ui_slider_change_fn_ptr fn, lh_ptr context)
{
    lh_assert_runtime_ref(self);
    self->change_fn = fn;
    self->change_context = context;
}

lh_void
lh_ui_slider_init(lh_ui_slider_t *self, const lh_math_rect_t *rect, lh_s32_t min_value,
                  lh_s32_t max_value, lh_s32_t value)
{
    lh_ui_slider_set_rect(self, rect);
    self->value = value;
    lh_ui_slider_set_range(self, min_value, max_value);
    lh_ui_slider_set_step(self, 1);
    lh_ui_slider_set_dragging(self, lh_bool_false);
    lh_ui_slider_set_active(self, lh_bool_false);
    lh_ui_slider_set_colors(self, 0x3A4552FFU, 0x3A6899FFU, 0xF0F4F8FFU);
    lh_ui_slider_set_focus_color(self, 0xFFFFFFFFU);
    lh_ui_slider_set_on_change(self, lh_null, lh_null);
}

lh_void
lh_ui_slider_paint(const lh_ui_slider_t *self, lh_draw_canvas_t *canvas)
{
    const lh_math_rect_t *rect = lh_ui_slider_get_rect(self);
    const lh_math_scalar_t x = lh_math_rect_get_x(rect);
    const lh_math_scalar_t y = lh_math_rect_get_y(rect);
    const lh_math_scalar_t w = lh_math_rect_get_width(rect);
    const lh_math_scalar_t h = lh_math_rect_get_height(rect);
    if (w <= 0 || h <= 0)
    {
        return;
    }

    const lh_math_scalar_t track_h = lh_math_clamp(h / 4, 2, lh_math_min(8, h));
    const lh_math_scalar_t track_y = y + (h - track_h) / 2;
    lh_math_rect_t track_rect;
    lh_math_rect_init(lh_addr_of(track_rect), x, track_y, w, track_h);
    lh_draw_canvas_fill_rect(canvas, lh_addr_of(track_rect), lh_ui_slider_get_track_color(self));

    const lh_math_scalar_t thumb_w = lh_math_clamp(h / 2, 4, lh_math_min(16, w));
    const lh_math_scalar_t travel = lh_math_max(0, w - thumb_w);
    const lh_s32_t min_v = lh_ui_slider_get_min(self);
    const lh_s32_t max_v = lh_ui_slider_get_max(self);
    const lh_s32_t span = max_v - min_v;
    const lh_s32_t val = lh_ui_slider_get_value(self);

    lh_math_scalar_t thumb_offset = 0;
    if (span > 0 && travel > 0)
    {
        const lh_s64_t num = lh_cast_static(lh_s64_t, val - min_v) * travel;
        thumb_offset = lh_cast_static(lh_math_scalar_t, (num + span / 2) / span);
    }

    const lh_math_scalar_t fill_w = lh_math_min(w, thumb_offset + thumb_w / 2);
    if (fill_w > 0)
    {
        lh_math_rect_t fill_rect;
        lh_math_rect_init(lh_addr_of(fill_rect), x, track_y, fill_w, track_h);
        lh_draw_canvas_fill_rect(canvas, lh_addr_of(fill_rect), lh_ui_slider_get_fill_color(self));
    }

    const lh_math_scalar_t thumb_h = lh_math_max(2, h - 2);
    lh_math_rect_t thumb_rect;
    lh_math_rect_init(lh_addr_of(thumb_rect), x + thumb_offset, y + (h - thumb_h) / 2, thumb_w,
                      thumb_h);
    lh_draw_canvas_fill_rect(canvas, lh_addr_of(thumb_rect), lh_ui_slider_get_thumb_color(self));

    if (lh_ui_slider_is_active(self))
    {
        lh_draw_canvas_border(canvas, rect, 1U, lh_ui_slider_get_focus_color(self));
    }
}

lh_bool_t
lh_ui_slider_try_handle(lh_ui_slider_t *self, const lh_input_event_t *event)
{
    lh_assert_runtime_ref(event);
    const lh_input_kind_t kind = lh_input_event_get_kind(event);

    if (kind == lh_input_kind_navigate && lh_ui_slider_is_active(self))
    {
        const lh_s32_t dx = lh_input_event_get_dx(event);
        if (dx == 0)
        {
            return lh_bool_false;
        }
        const lh_s32_t prev = lh_ui_slider_get_value(self);
        lh_ui_slider_set_value(self, prev + dx * lh_ui_slider_get_step(self));
        const lh_s32_t next = lh_ui_slider_get_value(self);
        if (next == prev)
        {
            return lh_bool_false;
        }
        lh_ui_slider_change_fn_ptr fn = lh_ui_slider_get_on_change(self);
        if (lh_null_ne(lh_ptr_rcast(lh_void, fn)))
        {
            fn(self, next, lh_ui_slider_get_change_context(self));
        }
        return lh_bool_true;
    }

    if (kind == lh_input_kind_pointer_up || kind == lh_input_kind_pointer_cancel ||
        kind == lh_input_kind_pointer_leave)
    {
        if (!lh_ui_slider_is_dragging(self))
        {
            return lh_bool_false;
        }
        lh_ui_slider_set_dragging(self, lh_bool_false);
        return lh_bool_true;
    }

    if (kind != lh_input_kind_pointer_down && kind != lh_input_kind_pointer_move)
    {
        return lh_bool_false;
    }

    const lh_math_rect_t *rect = lh_ui_slider_get_rect(self);
    const lh_math_scalar_t px = lh_input_coord_to_int(lh_input_event_get_x(event));
    const lh_math_scalar_t py = lh_input_coord_to_int(lh_input_event_get_y(event));

    if (kind == lh_input_kind_pointer_down)
    {
        lh_math_point_t point;
        lh_math_point_init(lh_addr_of(point), px, py);
        if (lh_input_event_get_button(event) != lh_input_button_primary ||
            !lh_math_rect_contains_point(rect, point))
        {
            return lh_bool_false;
        }
        lh_ui_slider_set_dragging(self, lh_bool_true);
    }
    else if (!lh_ui_slider_is_dragging(self))
    {
        return lh_bool_false;
    }

    const lh_math_scalar_t x = lh_math_rect_get_x(rect);
    const lh_math_scalar_t w = lh_math_rect_get_width(rect);
    const lh_math_scalar_t h = lh_math_rect_get_height(rect);
    const lh_math_scalar_t thumb_w = lh_math_clamp(h / 2, 4, lh_math_min(16, w));
    const lh_math_scalar_t travel = lh_math_max(0, w - thumb_w);
    const lh_s32_t min_v = lh_ui_slider_get_min(self);
    const lh_s32_t max_v = lh_ui_slider_get_max(self);
    const lh_s32_t span = max_v - min_v;
    const lh_s32_t prev = lh_ui_slider_get_value(self);

    if (span > 0 && travel > 0)
    {
        const lh_math_scalar_t pos = lh_math_clamp(px - (x + thumb_w / 2), 0, travel);
        const lh_s64_t num = lh_cast_static(lh_s64_t, pos) * span;
        const lh_s32_t raw = min_v + lh_cast_static(lh_s32_t, (num + travel / 2) / travel);
        lh_ui_slider_set_value(self, raw);
    }

    const lh_s32_t next = lh_ui_slider_get_value(self);
    if (next != prev)
    {
        lh_ui_slider_change_fn_ptr fn = lh_ui_slider_get_on_change(self);
        if (lh_null_ne(lh_ptr_rcast(lh_void, fn)))
        {
            fn(self, next, lh_ui_slider_get_change_context(self));
        }
        return lh_bool_true;
    }
    return kind == lh_input_kind_pointer_down;
}

const lh_math_rect_t *
lh_ui_slider_widget_get_rect(const lh_ptr instance)
{
    return lh_ui_slider_get_rect(lh_cast_static(const lh_ui_slider_t *, instance));
}

lh_void
lh_ui_slider_widget_arrange(lh_ptr instance, const lh_math_rect_t *rect)
{
    lh_ui_slider_set_rect(lh_cast_static(lh_ui_slider_t *, instance), rect);
}

lh_void
lh_ui_slider_widget_paint(const lh_ptr instance, lh_draw_canvas_t *canvas)
{
    lh_ui_slider_paint(lh_cast_static(const lh_ui_slider_t *, instance), canvas);
}

lh_bool_t
lh_ui_slider_widget_try_handle(lh_ptr instance, const lh_input_event_t *event)
{
    return lh_ui_slider_try_handle(lh_cast_static(lh_ui_slider_t *, instance), event);
}

lh_void
lh_ui_slider_widget_set_active(lh_ptr instance, lh_bool_t active)
{
    lh_ui_slider_set_active(lh_cast_static(lh_ui_slider_t *, instance), active);
}

static const lh_ui_widget_api_t lh_ui_slider_widget_api = {
    lh_ui_slider_widget_get_rect,   lh_null,
    lh_ui_slider_widget_arrange,    lh_ui_slider_widget_paint,
    lh_ui_slider_widget_try_handle, lh_ui_slider_widget_set_active};

const lh_ui_widget_api_t *
lh_ui_slider_get_widget_api(void)
{
    return lh_addr_of(lh_ui_slider_widget_api);
}
