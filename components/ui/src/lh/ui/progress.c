/**
 * @file progress.c
 * @brief An OS-free horizontal integer progress bar.
 */

#include <lh/ui/progress.h>

#include <lh/core/assert/runtime.h>

const lh_math_rect_t *
lh_ui_progress_get_rect(const lh_ui_progress_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->rect);
}

lh_void
lh_ui_progress_set_rect(lh_ui_progress_t *self, const lh_math_rect_t *rect)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(rect);
    self->rect = *rect;
}

lh_s32_t
lh_ui_progress_get_min(const lh_ui_progress_t *self)
{
    lh_assert_runtime_ref(self);
    return self->min_value;
}

lh_s32_t
lh_ui_progress_get_max(const lh_ui_progress_t *self)
{
    lh_assert_runtime_ref(self);
    return self->max_value;
}

lh_void
lh_ui_progress_set_range(lh_ui_progress_t *self, lh_s32_t min_value, lh_s32_t max_value)
{
    lh_assert_runtime_ref(self);
    self->min_value = min_value;
    self->max_value = lh_math_max(min_value, max_value);
    lh_ui_progress_set_value(self, lh_ui_progress_get_value(self));
}

lh_s32_t
lh_ui_progress_get_value(const lh_ui_progress_t *self)
{
    lh_assert_runtime_ref(self);
    return self->value;
}

lh_void
lh_ui_progress_set_value(lh_ui_progress_t *self, lh_s32_t value)
{
    lh_assert_runtime_ref(self);
    self->value = lh_math_clamp(value, lh_ui_progress_get_min(self), lh_ui_progress_get_max(self));
}

lh_u32_t
lh_ui_progress_get_track_color(const lh_ui_progress_t *self)
{
    lh_assert_runtime_ref(self);
    return self->track_color;
}

lh_u32_t
lh_ui_progress_get_fill_color(const lh_ui_progress_t *self)
{
    lh_assert_runtime_ref(self);
    return self->fill_color;
}

lh_u32_t
lh_ui_progress_get_border_color(const lh_ui_progress_t *self)
{
    lh_assert_runtime_ref(self);
    return self->border_color;
}

lh_void
lh_ui_progress_set_colors(lh_ui_progress_t *self, lh_u32_t track_color, lh_u32_t fill_color,
                          lh_u32_t border_color)
{
    lh_assert_runtime_ref(self);
    self->track_color = track_color;
    self->fill_color = fill_color;
    self->border_color = border_color;
}

lh_u16_t
lh_ui_progress_get_corner_radius(const lh_ui_progress_t *self)
{
    lh_assert_runtime_ref(self);
    return self->corner_radius;
}

lh_void
lh_ui_progress_set_corner_radius(lh_ui_progress_t *self, lh_u16_t radius)
{
    lh_assert_runtime_ref(self);
    self->corner_radius = radius;
}

lh_void
lh_ui_progress_init(lh_ui_progress_t *self, const lh_math_rect_t *rect, lh_s32_t min_value,
                    lh_s32_t max_value, lh_s32_t value)
{
    lh_ui_progress_set_rect(self, rect);
    self->value = value;
    lh_ui_progress_set_range(self, min_value, max_value);
    lh_ui_progress_set_colors(self, 0x22303FFFU, 0x3A8855FFU, 0x4A5B6DFFU);
    lh_ui_progress_set_corner_radius(self, 0U);
}

lh_void
lh_ui_progress_paint(const lh_ui_progress_t *self, lh_draw_canvas_t *canvas)
{
    const lh_math_rect_t *rect = lh_ui_progress_get_rect(self);
    const lh_math_scalar_t w = lh_math_rect_get_width(rect);
    const lh_math_scalar_t h = lh_math_rect_get_height(rect);
    if (w <= 0 || h <= 0)
    {
        return;
    }

    const lh_u16_t radius = lh_ui_progress_get_corner_radius(self);
    if (radius > 0U)
    {
        lh_draw_canvas_fill_round(canvas, rect, radius, lh_ui_progress_get_track_color(self));
    }
    else
    {
        lh_draw_canvas_fill_rect(canvas, rect, lh_ui_progress_get_track_color(self));
    }

    const lh_s32_t min_v = lh_ui_progress_get_min(self);
    const lh_s32_t max_v = lh_ui_progress_get_max(self);
    const lh_s32_t span = max_v - min_v;
    const lh_s32_t val = lh_ui_progress_get_value(self);

    if (span > 0 && val > min_v)
    {
        const lh_s64_t num = lh_cast_static(lh_s64_t, val - min_v) * w;
        const lh_math_scalar_t fill_w =
            lh_math_clamp(lh_cast_static(lh_math_scalar_t, (num + span / 2) / span), 0, w);
        if (fill_w > 0)
        {
            lh_math_rect_t fill_rect;
            lh_math_rect_init(lh_addr_of(fill_rect), lh_math_rect_get_x(rect),
                              lh_math_rect_get_y(rect), fill_w, h);
            if (radius > 0U)
            {
                lh_draw_canvas_fill_round(canvas, lh_addr_of(fill_rect), radius,
                                          lh_ui_progress_get_fill_color(self));
            }
            else
            {
                lh_draw_canvas_fill_rect(canvas, lh_addr_of(fill_rect),
                                         lh_ui_progress_get_fill_color(self));
            }
        }
    }

    const lh_u32_t border_color = lh_ui_progress_get_border_color(self);
    if ((border_color & 0xFFU) != 0U)
    {
        lh_draw_canvas_border(canvas, rect, 1U, border_color);
    }
}

const lh_math_rect_t *
lh_ui_progress_widget_get_rect(const lh_ptr instance)
{
    return lh_ui_progress_get_rect(lh_cast_static(const lh_ui_progress_t *, instance));
}

lh_void
lh_ui_progress_widget_arrange(lh_ptr instance, const lh_math_rect_t *rect)
{
    lh_ui_progress_set_rect(lh_cast_static(lh_ui_progress_t *, instance), rect);
}

lh_void
lh_ui_progress_widget_paint(const lh_ptr instance, lh_draw_canvas_t *canvas)
{
    lh_ui_progress_paint(lh_cast_static(const lh_ui_progress_t *, instance), canvas);
}

static const lh_ui_widget_api_t lh_ui_progress_widget_api = {
    lh_ui_progress_widget_get_rect, lh_null, lh_ui_progress_widget_arrange,
    lh_ui_progress_widget_paint,    lh_null, lh_null};

const lh_ui_widget_api_t *
lh_ui_progress_get_widget_api(void)
{
    return lh_addr_of(lh_ui_progress_widget_api);
}
