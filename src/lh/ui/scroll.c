/**
 * @file scroll.c
 * @brief An OS-free scrollable viewport container.
 */

#include <lh/ui/scroll.h>

#include <lh/core/assert/runtime.h>

const lh_math_rect_t *
lh_ui_scroll_get_rect(const lh_ui_scroll_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->rect);
}

lh_void
lh_ui_scroll_set_rect(lh_ui_scroll_t *self, const lh_math_rect_t *rect)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(rect);
    self->rect = *rect;
}

const lh_math_size_t *
lh_ui_scroll_get_content_size(const lh_ui_scroll_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->content_size);
}

lh_void
lh_ui_scroll_set_content_size(lh_ui_scroll_t *self, const lh_math_size_t *size)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(size);
    self->content_size = *size;
    lh_ui_scroll_set_scroll_x(self, lh_ui_scroll_get_scroll_x(self));
    lh_ui_scroll_set_scroll_y(self, lh_ui_scroll_get_scroll_y(self));
}

lh_math_scalar_t
lh_ui_scroll_get_scroll_x(const lh_ui_scroll_t *self)
{
    lh_assert_runtime_ref(self);
    return self->scroll_x;
}

lh_void
lh_ui_scroll_set_scroll_x(lh_ui_scroll_t *self, lh_math_scalar_t scroll_x)
{
    lh_assert_runtime_ref(self);
    const lh_math_scalar_t max_x = lh_ui_scroll_get_max_scroll_x(self);
    self->scroll_x = lh_math_clamp(scroll_x, 0, max_x);
}

lh_math_scalar_t
lh_ui_scroll_get_scroll_y(const lh_ui_scroll_t *self)
{
    lh_assert_runtime_ref(self);
    return self->scroll_y;
}

lh_void
lh_ui_scroll_set_scroll_y(lh_ui_scroll_t *self, lh_math_scalar_t scroll_y)
{
    lh_assert_runtime_ref(self);
    const lh_math_scalar_t max_y = lh_ui_scroll_get_max_scroll_y(self);
    self->scroll_y = lh_math_clamp(scroll_y, 0, max_y);
}

lh_math_scalar_t
lh_ui_scroll_get_wheel_step(const lh_ui_scroll_t *self)
{
    lh_assert_runtime_ref(self);
    return self->wheel_step;
}

lh_void
lh_ui_scroll_set_wheel_step(lh_ui_scroll_t *self, lh_math_scalar_t step)
{
    lh_assert_runtime_ref(self);
    self->wheel_step = lh_math_max(1, step);
}

const lh_ui_widget_t *
lh_ui_scroll_get_child(const lh_ui_scroll_t *self)
{
    lh_assert_runtime_ref(self);
    return self->child;
}

lh_ui_widget_t *
lh_ui_scroll_get_child_mut(lh_ui_scroll_t *self)
{
    lh_assert_runtime_ref(self);
    return self->child;
}

lh_void
lh_ui_scroll_set_child(lh_ui_scroll_t *self, lh_ui_widget_t *child)
{
    lh_assert_runtime_ref(self);
    self->child = child;
}

lh_math_scalar_t
lh_ui_scroll_get_max_scroll_x(const lh_ui_scroll_t *self)
{
    const lh_math_scalar_t content_w = lh_math_size_get_width(lh_ui_scroll_get_content_size(self));
    const lh_math_scalar_t view_w = lh_math_rect_get_width(lh_ui_scroll_get_rect(self));
    return lh_math_max(0, content_w - view_w);
}

lh_math_scalar_t
lh_ui_scroll_get_max_scroll_y(const lh_ui_scroll_t *self)
{
    const lh_math_scalar_t content_h = lh_math_size_get_height(lh_ui_scroll_get_content_size(self));
    const lh_math_scalar_t view_h = lh_math_rect_get_height(lh_ui_scroll_get_rect(self));
    return lh_math_max(0, content_h - view_h);
}

lh_void
lh_ui_scroll_init(lh_ui_scroll_t *self, const lh_math_rect_t *rect, lh_ui_widget_t *child)
{
    lh_ui_scroll_set_rect(self, rect);
    lh_ui_scroll_set_child(self, child);
    lh_ui_scroll_set_wheel_step(self, 24);
    lh_ui_scroll_set_scroll_x(self, 0);
    lh_ui_scroll_set_scroll_y(self, 0);
    lh_ui_scroll_set_content_size(self, lh_math_rect_get_size(rect));
}

lh_void
lh_ui_scroll_measure(const lh_ui_scroll_t *self, const lh_math_size_t *available,
                     lh_math_size_t *out_desired)
{
    lh_assert_runtime_ref(available);
    lh_assert_runtime_ref(out_desired);
    const lh_ui_widget_t *child = lh_ui_scroll_get_child(self);
    if (lh_ptr_is_null(child))
    {
        *out_desired = *lh_math_rect_get_size(lh_ui_scroll_get_rect(self));
        return;
    }

    lh_math_size_t child_desired;
    lh_ui_widget_measure(child, available, lh_addr_of(child_desired));
    lh_math_size_init(out_desired,
                      lh_math_min(lh_math_size_get_width(available),
                                  lh_math_size_get_width(lh_addr_of(child_desired))),
                      lh_math_min(lh_math_size_get_height(available),
                                  lh_math_size_get_height(lh_addr_of(child_desired))));
}

lh_void
lh_ui_scroll_arrange(lh_ui_scroll_t *self, const lh_math_rect_t *rect)
{
    lh_ui_scroll_set_rect(self, rect);
    lh_ui_widget_t *child = lh_ui_scroll_get_child_mut(self);
    if (lh_ptr_is_null(child))
    {
        lh_ui_scroll_set_content_size(self, lh_math_rect_get_size(rect));
        return;
    }

    const lh_math_size_t *view_size = lh_math_rect_get_size(rect);
    lh_math_size_t desired;
    lh_ui_widget_measure(child, view_size, lh_addr_of(desired));

    const lh_math_scalar_t content_w =
        lh_math_max(lh_math_size_get_width(view_size), lh_math_size_get_width(lh_addr_of(desired)));
    const lh_math_scalar_t content_h = lh_math_max(lh_math_size_get_height(view_size),
                                                   lh_math_size_get_height(lh_addr_of(desired)));

    lh_math_rect_t child_rect;
    lh_math_rect_init(lh_addr_of(child_rect), lh_math_rect_get_x(rect), lh_math_rect_get_y(rect),
                      content_w, content_h);
    lh_ui_widget_arrange(child, lh_addr_of(child_rect));

    lh_math_size_t content_size;
    lh_math_size_init(lh_addr_of(content_size), content_w, content_h);
    lh_ui_scroll_set_content_size(self, lh_addr_of(content_size));
}

lh_void
lh_ui_scroll_paint(const lh_ui_scroll_t *self, lh_draw_canvas_t *canvas)
{
    const lh_ui_widget_t *child = lh_ui_scroll_get_child(self);
    if (lh_ptr_is_null(child))
    {
        return;
    }

    const lh_math_rect_t *rect = lh_ui_scroll_get_rect(self);
    const lh_math_scalar_t sx = lh_ui_scroll_get_scroll_x(self);
    const lh_math_scalar_t sy = lh_ui_scroll_get_scroll_y(self);

    lh_draw_canvas_clip(canvas, rect);
    if (sx != 0 || sy != 0)
    {
        lh_draw_canvas_translate(canvas, -sx, -sy);
    }
    if (lh_draw_canvas_is_rect_visible(canvas, lh_ui_widget_get_rect(child)))
    {
        lh_ui_widget_paint(child, canvas);
    }
    if (sx != 0 || sy != 0)
    {
        lh_draw_canvas_translate(canvas, sx, sy);
    }
    lh_draw_canvas_unclip(canvas);
}

lh_bool_t
lh_ui_scroll_try_handle(lh_ui_scroll_t *self, const lh_input_event_t *event)
{
    lh_assert_runtime_ref(event);
    const lh_input_kind_t kind = lh_input_event_get_kind(event);
    lh_ui_widget_t *child = lh_ui_scroll_get_child_mut(self);

    if (kind == lh_input_kind_pointer_leave || kind == lh_input_kind_pointer_cancel ||
        !lh_input_event_is_pointer(event))
    {
        if (lh_ptr_is_null(child))
        {
            return lh_bool_false;
        }
        return lh_ui_widget_try_handle(child, event);
    }

    lh_math_point_t point;
    lh_math_point_init(lh_addr_of(point), lh_input_coord_to_int(lh_input_event_get_x(event)),
                       lh_input_coord_to_int(lh_input_event_get_y(event)));
    const lh_bool_t inside = lh_math_rect_contains_point(lh_ui_scroll_get_rect(self), point);

    if (!inside)
    {
        if (kind == lh_input_kind_pointer_move && lh_null_ne(child))
        {
            lh_input_event_t leave;
            lh_input_event_init_pointer(lh_addr_of(leave), lh_input_kind_pointer_leave,
                                        lh_input_event_get_device_kind(event),
                                        lh_input_event_get_pointer(event), lh_input_button_none,
                                        lh_input_event_get_x(event), lh_input_event_get_y(event),
                                        lh_input_event_get_time(event));
            return lh_ui_widget_try_handle(child, lh_addr_of(leave));
        }
        return lh_bool_false;
    }

    const lh_math_scalar_t sx = lh_ui_scroll_get_scroll_x(self);
    const lh_math_scalar_t sy = lh_ui_scroll_get_scroll_y(self);

    if (kind == lh_input_kind_wheel)
    {
        const lh_math_scalar_t wheel_step = lh_ui_scroll_get_wheel_step(self);
        const lh_s32_t dx = lh_input_event_get_dx(event);
        const lh_s32_t dy = lh_input_event_get_dy(event);
        lh_bool_t scrolled = lh_bool_false;

        if (dy != 0)
        {
            lh_math_scalar_t step_y =
                lh_cast_static(lh_math_scalar_t, -(dy * wheel_step) / LH_INPUT_WHEEL_NOTCH);
            if (step_y == 0)
            {
                step_y = (dy > 0) ? -1 : 1;
            }
            lh_ui_scroll_set_scroll_y(self, sy + step_y);
            if (lh_ui_scroll_get_scroll_y(self) != sy)
            {
                scrolled = lh_bool_true;
            }
        }
        if (dx != 0)
        {
            lh_math_scalar_t step_x =
                lh_cast_static(lh_math_scalar_t, -(dx * wheel_step) / LH_INPUT_WHEEL_NOTCH);
            if (step_x == 0)
            {
                step_x = (dx > 0) ? -1 : 1;
            }
            lh_ui_scroll_set_scroll_x(self, sx + step_x);
            if (lh_ui_scroll_get_scroll_x(self) != sx)
            {
                scrolled = lh_bool_true;
            }
        }
        if (scrolled)
        {
            return lh_bool_true;
        }
    }

    if (lh_ptr_is_null(child))
    {
        return lh_bool_false;
    }

    if (sx == 0 && sy == 0)
    {
        return lh_ui_widget_try_handle(child, event);
    }

    lh_input_event_t mapped = *event;
    const lh_input_coord_t mx = lh_input_event_get_x(event) + lh_input_coord_from_int(sx);
    const lh_input_coord_t my = lh_input_event_get_y(event) + lh_input_coord_from_int(sy);
    if (kind == lh_input_kind_wheel)
    {
        lh_input_event_init_wheel(lh_addr_of(mapped), mx, my, lh_input_event_get_dx(event),
                                  lh_input_event_get_dy(event), lh_input_event_get_time(event));
    }
    else
    {
        lh_input_event_init_pointer(lh_addr_of(mapped), kind, lh_input_event_get_device_kind(event),
                                    lh_input_event_get_pointer(event),
                                    lh_input_event_get_button(event), mx, my,
                                    lh_input_event_get_time(event));
        lh_input_event_set_count(lh_addr_of(mapped), lh_input_event_get_count(event));
        lh_input_event_set_delta(lh_addr_of(mapped), lh_input_event_get_dx(event),
                                 lh_input_event_get_dy(event));
    }
    lh_input_event_set_mods(lh_addr_of(mapped), lh_input_event_get_mods(event));
    lh_input_event_set_buttons(lh_addr_of(mapped), lh_input_event_get_buttons(event));
    lh_input_event_set_flags(lh_addr_of(mapped), lh_input_event_get_flags(event));
    lh_input_event_set_device(lh_addr_of(mapped), lh_input_event_get_device(event));
    return lh_ui_widget_try_handle(child, lh_addr_of(mapped));
}

lh_void
lh_ui_scroll_set_active(lh_ui_scroll_t *self, lh_bool_t active)
{
    lh_ui_widget_t *child = lh_ui_scroll_get_child_mut(self);
    if (lh_null_ne(child))
    {
        lh_ui_widget_set_active(child, active);
    }
}

const lh_math_rect_t *
lh_ui_scroll_widget_get_rect(const lh_ptr instance)
{
    return lh_ui_scroll_get_rect(lh_cast_static(const lh_ui_scroll_t *, instance));
}

lh_void
lh_ui_scroll_widget_measure(const lh_ptr instance, const lh_math_size_t *available,
                            lh_math_size_t *out_desired)
{
    lh_ui_scroll_measure(lh_cast_static(const lh_ui_scroll_t *, instance), available, out_desired);
}

lh_void
lh_ui_scroll_widget_arrange(lh_ptr instance, const lh_math_rect_t *rect)
{
    lh_ui_scroll_arrange(lh_cast_static(lh_ui_scroll_t *, instance), rect);
}

lh_void
lh_ui_scroll_widget_paint(const lh_ptr instance, lh_draw_canvas_t *canvas)
{
    lh_ui_scroll_paint(lh_cast_static(const lh_ui_scroll_t *, instance), canvas);
}

lh_bool_t
lh_ui_scroll_widget_try_handle(lh_ptr instance, const lh_input_event_t *event)
{
    return lh_ui_scroll_try_handle(lh_cast_static(lh_ui_scroll_t *, instance), event);
}

lh_void
lh_ui_scroll_widget_set_active(lh_ptr instance, lh_bool_t active)
{
    lh_ui_scroll_set_active(lh_cast_static(lh_ui_scroll_t *, instance), active);
}

static const lh_ui_widget_api_t lh_ui_scroll_widget_api = {
    lh_ui_scroll_widget_get_rect, lh_ui_scroll_widget_measure,    lh_ui_scroll_widget_arrange,
    lh_ui_scroll_widget_paint,    lh_ui_scroll_widget_try_handle, lh_ui_scroll_widget_set_active};

const lh_ui_widget_api_t *
lh_ui_scroll_get_widget_api(void)
{
    return lh_addr_of(lh_ui_scroll_widget_api);
}

lh_void
lh_ui_visible_range(lh_usize_t count, lh_math_scalar_t stride, lh_math_scalar_t scroll,
                    lh_math_scalar_t view_size, lh_usize_t *out_begin, lh_usize_t *out_end)
{
    lh_assert_runtime_ref(out_begin);
    lh_assert_runtime_ref(out_end);
    if (count == 0U || lh_math_le(stride, 0) || lh_math_le(view_size, 0))
    {
        *out_begin = 0U;
        *out_end = 0U;
        return;
    }

    lh_usize_t begin = lh_math_gt(scroll, 0) ? lh_cast_static(lh_usize_t, scroll / stride) : 0U;
    if (begin > count)
    {
        begin = count;
    }

    const lh_math_scalar_t end_limit = scroll + view_size;
    lh_usize_t end = lh_math_gt(end_limit, 0)
                         ? lh_cast_static(lh_usize_t, (end_limit + stride - 1) / stride)
                         : 0U;
    if (end > count)
    {
        end = count;
    }
    if (end < begin)
    {
        end = begin;
    }
    *out_begin = begin;
    *out_end = end;
}
