/**
 * @file panel.c
 * @brief An OS-free UI container panel.
 */

#include <lh/ui/panel.h>

#include <lh/core/assert/runtime.h>

const lh_math_rect_t *
lh_ui_panel_get_rect(const lh_ui_panel_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->rect);
}

lh_void
lh_ui_panel_set_rect(lh_ui_panel_t *self, const lh_math_rect_t *rect)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(rect);
    self->rect = *rect;
}

lh_u32_t
lh_ui_panel_get_bg_color(const lh_ui_panel_t *self)
{
    lh_assert_runtime_ref(self);
    return self->bg_color;
}

lh_void
lh_ui_panel_set_bg_color(lh_ui_panel_t *self, lh_u32_t color)
{
    lh_assert_runtime_ref(self);
    self->bg_color = color;
}

lh_u32_t
lh_ui_panel_get_border_color(const lh_ui_panel_t *self)
{
    lh_assert_runtime_ref(self);
    return self->border_color;
}

lh_void
lh_ui_panel_set_border_color(lh_ui_panel_t *self, lh_u32_t color)
{
    lh_assert_runtime_ref(self);
    self->border_color = color;
}

lh_u16_t
lh_ui_panel_get_border_width(const lh_ui_panel_t *self)
{
    lh_assert_runtime_ref(self);
    return self->border_width;
}

lh_void
lh_ui_panel_set_border_width(lh_ui_panel_t *self, lh_u16_t width)
{
    lh_assert_runtime_ref(self);
    self->border_width = width;
}

lh_u16_t
lh_ui_panel_get_corner_radius(const lh_ui_panel_t *self)
{
    lh_assert_runtime_ref(self);
    return self->corner_radius;
}

lh_void
lh_ui_panel_set_corner_radius(lh_ui_panel_t *self, lh_u16_t radius)
{
    lh_assert_runtime_ref(self);
    self->corner_radius = radius;
}

lh_math_scalar_t
lh_ui_panel_get_padding(const lh_ui_panel_t *self)
{
    lh_assert_runtime_ref(self);
    return self->padding;
}

lh_void
lh_ui_panel_set_padding(lh_ui_panel_t *self, lh_math_scalar_t padding)
{
    lh_assert_runtime_ref(self);
    self->padding = padding;
}

const lh_ui_widget_t *
lh_ui_panel_get_child(const lh_ui_panel_t *self)
{
    lh_assert_runtime_ref(self);
    return self->child;
}

lh_ui_widget_t *
lh_ui_panel_get_child_mut(lh_ui_panel_t *self)
{
    lh_assert_runtime_ref(self);
    return self->child;
}

lh_void
lh_ui_panel_set_child(lh_ui_panel_t *self, lh_ui_widget_t *child)
{
    lh_assert_runtime_ref(self);
    self->child = child;
}

lh_void
lh_ui_panel_init(lh_ui_panel_t *self, const lh_math_rect_t *rect, lh_u32_t bg_color)
{
    lh_ui_panel_set_rect(self, rect);
    lh_ui_panel_set_bg_color(self, bg_color);
    lh_ui_panel_set_border_color(self, 0U);
    lh_ui_panel_set_border_width(self, 0U);
    lh_ui_panel_set_corner_radius(self, 0U);
    lh_ui_panel_set_padding(self, 0);
    lh_ui_panel_set_child(self, lh_null);
}

lh_void
lh_ui_panel_set_border(lh_ui_panel_t *self, lh_u16_t width, lh_u32_t color)
{
    lh_ui_panel_set_border_width(self, width);
    lh_ui_panel_set_border_color(self, color);
}

lh_void
lh_ui_panel_measure(const lh_ui_panel_t *self, const lh_math_size_t *available,
                    lh_math_size_t *out_desired)
{
    lh_assert_runtime_ref(out_desired);
    const lh_ui_widget_t *child = lh_ui_panel_get_child(self);
    if (lh_ptr_is_null(child))
    {
        *out_desired = *lh_math_rect_get_size(lh_ui_panel_get_rect(self));
        return;
    }

    const lh_math_scalar_t inset =
        lh_cast_static(lh_math_scalar_t, lh_ui_panel_get_border_width(self)) +
        lh_ui_panel_get_padding(self);
    const lh_math_scalar_t total_inset = inset * 2;
    lh_math_size_t inner_available;
    lh_math_size_init(lh_addr_of(inner_available),
                      lh_math_max(0, lh_math_size_get_width(available) - total_inset),
                      lh_math_max(0, lh_math_size_get_height(available) - total_inset));

    lh_math_size_t child_desired;
    lh_ui_widget_measure(child, lh_addr_of(inner_available), lh_addr_of(child_desired));
    lh_math_size_init(out_desired, lh_math_size_get_width(lh_addr_of(child_desired)) + total_inset,
                      lh_math_size_get_height(lh_addr_of(child_desired)) + total_inset);
}

lh_void
lh_ui_panel_arrange(lh_ui_panel_t *self, const lh_math_rect_t *rect)
{
    lh_ui_panel_set_rect(self, rect);
    lh_ui_widget_t *child = lh_ui_panel_get_child_mut(self);
    if (lh_ptr_is_null(child))
    {
        return;
    }

    const lh_math_scalar_t inset =
        lh_cast_static(lh_math_scalar_t, lh_ui_panel_get_border_width(self)) +
        lh_ui_panel_get_padding(self);
    const lh_math_scalar_t total_inset = inset * 2;
    lh_math_rect_t inner;
    lh_math_rect_init(lh_addr_of(inner), lh_math_rect_get_x(rect) + inset,
                      lh_math_rect_get_y(rect) + inset,
                      lh_math_max(0, lh_math_rect_get_width(rect) - total_inset),
                      lh_math_max(0, lh_math_rect_get_height(rect) - total_inset));
    lh_ui_widget_arrange(child, lh_addr_of(inner));
}

lh_void
lh_ui_panel_paint(const lh_ui_panel_t *self, lh_draw_canvas_t *canvas)
{
    const lh_math_rect_t *rect = lh_ui_panel_get_rect(self);
    const lh_u32_t bg_color = lh_ui_panel_get_bg_color(self);
    if ((bg_color & 0xFFU) != 0U)
    {
        const lh_u16_t radius = lh_ui_panel_get_corner_radius(self);
        if (radius > 0U)
        {
            lh_draw_canvas_fill_round(canvas, rect, radius, bg_color);
        }
        else
        {
            lh_draw_canvas_fill_rect(canvas, rect, bg_color);
        }
    }

    const lh_u16_t border_width = lh_ui_panel_get_border_width(self);
    if (border_width > 0U)
    {
        lh_draw_canvas_border(canvas, rect, border_width, lh_ui_panel_get_border_color(self));
    }

    const lh_ui_widget_t *child = lh_ui_panel_get_child(self);
    if (lh_null_ne(child))
    {
        lh_ui_widget_paint(child, canvas);
    }
}

lh_bool_t
lh_ui_panel_try_handle(lh_ui_panel_t *self, const lh_input_event_t *event)
{
    lh_ui_widget_t *child = lh_ui_panel_get_child_mut(self);
    if (lh_ptr_is_null(child))
    {
        return lh_bool_false;
    }
    return lh_ui_widget_try_handle(child, event);
}

lh_void
lh_ui_panel_set_active(lh_ui_panel_t *self, lh_bool_t active)
{
    lh_ui_widget_t *child = lh_ui_panel_get_child_mut(self);
    if (lh_null_ne(child))
    {
        lh_ui_widget_set_active(child, active);
    }
}

const lh_math_rect_t *
lh_ui_panel_widget_get_rect(const lh_ptr instance)
{
    return lh_ui_panel_get_rect(lh_cast_static(const lh_ui_panel_t *, instance));
}

lh_void
lh_ui_panel_widget_measure(const lh_ptr instance, const lh_math_size_t *available,
                           lh_math_size_t *out_desired)
{
    lh_ui_panel_measure(lh_cast_static(const lh_ui_panel_t *, instance), available, out_desired);
}

lh_void
lh_ui_panel_widget_arrange(lh_ptr instance, const lh_math_rect_t *rect)
{
    lh_ui_panel_arrange(lh_cast_static(lh_ui_panel_t *, instance), rect);
}

lh_void
lh_ui_panel_widget_paint(const lh_ptr instance, lh_draw_canvas_t *canvas)
{
    lh_ui_panel_paint(lh_cast_static(const lh_ui_panel_t *, instance), canvas);
}

lh_bool_t
lh_ui_panel_widget_try_handle(lh_ptr instance, const lh_input_event_t *event)
{
    return lh_ui_panel_try_handle(lh_cast_static(lh_ui_panel_t *, instance), event);
}

lh_void
lh_ui_panel_widget_set_active(lh_ptr instance, lh_bool_t active)
{
    lh_ui_panel_set_active(lh_cast_static(lh_ui_panel_t *, instance), active);
}

static const lh_ui_widget_api_t lh_ui_panel_widget_api = {
    lh_ui_panel_widget_get_rect, lh_ui_panel_widget_measure,    lh_ui_panel_widget_arrange,
    lh_ui_panel_widget_paint,    lh_ui_panel_widget_try_handle, lh_ui_panel_widget_set_active};

const lh_ui_widget_api_t *
lh_ui_panel_get_widget_api(void)
{
    return lh_addr_of(lh_ui_panel_widget_api);
}
