/**
 * @file button.c
 * @brief An OS-free UI button.
 */

#include <lh/ui/button.h>

#include <lh/core/assert/runtime.h>

const lh_math_rect_t *
lh_ui_button_get_rect(const lh_ui_button_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->rect);
}

lh_ui_button_state_t
lh_ui_button_get_state(const lh_ui_button_t *self)
{
    lh_assert_runtime_ref(self);
    return self->state;
}

lh_bool_t
lh_ui_button_is_active(const lh_ui_button_t *self)
{
    lh_assert_runtime_ref(self);
    return self->active;
}

lh_u32_t
lh_ui_button_get_color(const lh_ui_button_t *self, lh_ui_button_state_t state)
{
    lh_assert_runtime_ref(self);
    switch (state)
    {
    case lh_ui_button_state_hover:
        return self->hover_color;
    case lh_ui_button_state_pressed:
        return self->pressed_color;
    case lh_ui_button_state_idle:
    default:
        return self->idle_color;
    }
}

lh_u32_t
lh_ui_button_get_focus_color(const lh_ui_button_t *self)
{
    lh_assert_runtime_ref(self);
    return self->focus_color;
}

lh_u16_t
lh_ui_button_get_corner_radius(const lh_ui_button_t *self)
{
    lh_assert_runtime_ref(self);
    return self->corner_radius;
}

lh_void
lh_ui_button_set_rect(lh_ui_button_t *self, const lh_math_rect_t *rect)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(rect);
    self->rect = *rect;
}

lh_void
lh_ui_button_set_state(lh_ui_button_t *self, lh_ui_button_state_t state)
{
    lh_assert_runtime_ref(self);
    self->state = state;
}

lh_void
lh_ui_button_set_active(lh_ui_button_t *self, lh_bool_t active)
{
    lh_assert_runtime_ref(self);
    self->active = active;
}

lh_void
lh_ui_button_set_colors(lh_ui_button_t *self, lh_u32_t idle_color, lh_u32_t hover_color,
                        lh_u32_t pressed_color)
{
    lh_assert_runtime_ref(self);
    self->idle_color = idle_color;
    self->hover_color = hover_color;
    self->pressed_color = pressed_color;
}

lh_void
lh_ui_button_set_focus_color(lh_ui_button_t *self, lh_u32_t color)
{
    lh_assert_runtime_ref(self);
    self->focus_color = color;
}

lh_void
lh_ui_button_set_corner_radius(lh_ui_button_t *self, lh_u16_t radius)
{
    lh_assert_runtime_ref(self);
    self->corner_radius = radius;
}

lh_void
lh_ui_button_set_activate(lh_ui_button_t *self, lh_ui_button_activate_fn_ptr fn, lh_ptr context)
{
    lh_assert_runtime_ref(self);
    self->activate_fn = fn;
    self->activate_context = context;
}

lh_void
lh_ui_button_init(lh_ui_button_t *self, const lh_math_rect_t *rect, lh_u32_t idle_color,
                  lh_u32_t hover_color, lh_u32_t pressed_color)
{
    lh_assert_runtime_ref(self);
    lh_ui_button_set_rect(self, rect);
    lh_ui_button_set_colors(self, idle_color, hover_color, pressed_color);
    lh_ui_button_set_focus_color(self, 0xFFD24AFF);
    lh_ui_button_set_corner_radius(self, 0U);
    lh_ui_button_set_state(self, lh_ui_button_state_idle);
    lh_ui_button_set_active(self, lh_bool_false);
    lh_ui_button_set_activate(self, lh_null, lh_null);
}

lh_bool_t
lh_ui_button_try_handle(lh_ui_button_t *self, const lh_input_event_t *event)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(event);

    const lh_input_kind_t kind = lh_input_event_get_kind(event);

    if (kind == lh_input_kind_click)
    {
        lh_math_point_t point;
        lh_math_point_init(&point, lh_input_coord_to_int(lh_input_event_get_x(event)),
                           lh_input_coord_to_int(lh_input_event_get_y(event)));
        if (lh_math_rect_contains_point(lh_ui_button_get_rect(self), point) &&
            self->activate_fn != lh_null)
        {
            self->activate_fn(self, lh_input_event_get_count(event), self->activate_context);
        }
        return lh_bool_false;
    }

    if (kind == lh_input_kind_activate)
    {
        if (lh_ui_button_is_active(self) && self->activate_fn != lh_null)
        {
            self->activate_fn(self, 1U, self->activate_context);
        }
        return lh_bool_false;
    }

    if (kind != lh_input_kind_pointer_move && kind != lh_input_kind_pointer_enter &&
        kind != lh_input_kind_pointer_leave && kind != lh_input_kind_pointer_down &&
        kind != lh_input_kind_pointer_up && kind != lh_input_kind_pointer_cancel)
    {
        return lh_bool_false;
    }

    lh_math_point_t point;
    lh_math_point_init(&point, lh_input_coord_to_int(lh_input_event_get_x(event)),
                       lh_input_coord_to_int(lh_input_event_get_y(event)));
    const lh_bool_t inside = kind != lh_input_kind_pointer_leave &&
                             kind != lh_input_kind_pointer_cancel &&
                             lh_math_rect_contains_point(lh_ui_button_get_rect(self), point);
    const lh_ui_button_state_t before = lh_ui_button_get_state(self);

    if (kind == lh_input_kind_pointer_cancel)
    {
        lh_ui_button_set_state(self, lh_ui_button_state_idle);
    }
    else if (kind == lh_input_kind_pointer_down && inside &&
             lh_input_event_get_button(event) == lh_input_button_primary)
    {
        lh_ui_button_set_state(self, lh_ui_button_state_pressed);
    }
    else if (kind == lh_input_kind_pointer_up &&
             lh_input_event_get_button(event) == lh_input_button_primary)
    {
        lh_ui_button_set_state(self, inside ? lh_ui_button_state_hover : lh_ui_button_state_idle);
    }
    else if (inside && lh_ui_button_get_state(self) != lh_ui_button_state_pressed)
    {
        lh_ui_button_set_state(self, lh_ui_button_state_hover);
    }
    else if (!inside && lh_ui_button_get_state(self) != lh_ui_button_state_pressed)
    {
        lh_ui_button_set_state(self, lh_ui_button_state_idle);
    }

    return before != lh_ui_button_get_state(self);
}

lh_void
lh_ui_button_paint(const lh_ui_button_t *self, lh_draw_canvas_t *canvas)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(canvas);
    const lh_u32_t body_color = lh_ui_button_get_color(self, lh_ui_button_get_state(self));
    const lh_u16_t radius = lh_ui_button_get_corner_radius(self);
    if (radius > 0U)
    {
        lh_draw_canvas_fill_round(canvas, lh_ui_button_get_rect(self), radius, body_color);
    }
    else
    {
        lh_draw_canvas_fill_rect(canvas, lh_ui_button_get_rect(self), body_color);
    }

    if (!lh_ui_button_is_active(self))
    {
        return;
    }

    const lh_math_rect_t *button_rect = lh_ui_button_get_rect(self);
    const lh_math_scalar_t width = lh_math_rect_get_width(button_rect);
    const lh_math_scalar_t height = lh_math_rect_get_height(button_rect);
    if (width < 4 || height < 4)
    {
        return;
    }

    const lh_math_scalar_t x = lh_math_rect_get_x(button_rect);
    const lh_math_scalar_t y = lh_math_rect_get_y(button_rect);
    const lh_math_scalar_t inner_width = width - 4;
    const lh_math_scalar_t inner_height = height - 4;
    lh_math_rect_t top;
    lh_math_rect_t bottom;
    lh_math_rect_t left;
    lh_math_rect_t right;
    lh_math_rect_init(&top, x + 2, y + 2, inner_width, 2);
    lh_math_rect_init(&bottom, x + 2, y + height - 4, inner_width, 2);
    lh_math_rect_init(&left, x + 2, y + 4, 2, inner_height - 4);
    lh_math_rect_init(&right, x + width - 4, y + 4, 2, inner_height - 4);
    const lh_u32_t color = lh_ui_button_get_focus_color(self);
    lh_draw_canvas_fill_rect(canvas, &top, color);
    lh_draw_canvas_fill_rect(canvas, &bottom, color);
    if (inner_height > 4)
    {
        lh_draw_canvas_fill_rect(canvas, &left, color);
        lh_draw_canvas_fill_rect(canvas, &right, color);
    }
}

const lh_math_rect_t *
lh_ui_button_widget_get_rect(const lh_ptr instance)
{
    return lh_ui_button_get_rect(lh_cast_static(const lh_ui_button_t *, instance));
}

lh_void
lh_ui_button_widget_arrange(lh_ptr instance, const lh_math_rect_t *rect)
{
    lh_ui_button_set_rect(lh_cast_static(lh_ui_button_t *, instance), rect);
}

lh_void
lh_ui_button_widget_paint(const lh_ptr instance, lh_draw_canvas_t *canvas)
{
    lh_ui_button_paint(lh_cast_static(const lh_ui_button_t *, instance), canvas);
}

lh_bool_t
lh_ui_button_widget_try_handle(lh_ptr instance, const lh_input_event_t *event)
{
    return lh_ui_button_try_handle(lh_cast_static(lh_ui_button_t *, instance), event);
}

lh_void
lh_ui_button_widget_set_active(lh_ptr instance, lh_bool_t active)
{
    lh_ui_button_set_active(lh_cast_static(lh_ui_button_t *, instance), active);
}

static const lh_ui_widget_ops_t lh_ui_button_widget_ops = {
    lh_ui_button_widget_get_rect,   lh_null,
    lh_ui_button_widget_arrange,    lh_ui_button_widget_paint,
    lh_ui_button_widget_try_handle, lh_ui_button_widget_set_active};

const lh_ui_widget_ops_t *
lh_ui_button_get_widget_ops(void)
{
    return lh_addr_of(lh_ui_button_widget_ops);
}
