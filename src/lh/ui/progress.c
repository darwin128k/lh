/** @file progress.c @brief Range-backed progress meter. */

#include <lh/ui/progress.h>

#include <lh/core/util/addr.h>
#include <lh/core/util/interval.h>
#include <lh/ui/box.h>

static const lh_ui_object_class_t lh_ui_progress_class = {lh_ui_progress_paint,
                                                          lh_null,
                                                          lh_null,
                                                          lh_null,
                                                          lh_null,
                                                          lh_null,
                                                          lh_null,
                                                          lh_null,
                                                          lh_null,
                                                          lh_null};

lh_ui_object_t *
lh_ui_progress_get_object_mut(lh_ui_progress_t *self)
{
    return &self->object;
}

lh_u16_t
lh_ui_progress_get_minimum(const lh_ui_progress_t *self)
{
    return self->minimum;
}

lh_u16_t
lh_ui_progress_get_maximum(const lh_ui_progress_t *self)
{
    return self->maximum;
}

lh_u16_t
lh_ui_progress_get_value(const lh_ui_progress_t *self)
{
    return self->value;
}

lh_bool_t
lh_ui_progress_is_vertical(const lh_ui_progress_t *self)
{
    return self->vertical;
}

void
lh_ui_progress_set_minimum(lh_ui_progress_t *self, lh_u16_t minimum)
{
    self->minimum = minimum;
}

void
lh_ui_progress_set_maximum(lh_ui_progress_t *self, lh_u16_t maximum)
{
    self->maximum = maximum;
}

void
lh_ui_progress_set_value(lh_ui_progress_t *self, lh_u16_t value)
{
    self->value = value;
}

void
lh_ui_progress_set_vertical(lh_ui_progress_t *self, lh_bool_t vertical)
{
    self->vertical = vertical;
}

void
lh_ui_progress_set_range(lh_ui_progress_t *self, lh_u16_t minimum, lh_u16_t maximum)
{
    lh_u16_t value = lh_ui_progress_get_value(self);
    if (maximum < minimum)
    {
        maximum = minimum;
    }
    if (value < minimum)
    {
        value = minimum;
    }
    if (value > maximum)
    {
        value = maximum;
    }
    if (lh_ui_progress_get_minimum(self) == minimum &&
        lh_ui_progress_get_maximum(self) == maximum && lh_ui_progress_get_value(self) == value)
    {
        return;
    }
    lh_ui_progress_set_minimum(self, minimum);
    lh_ui_progress_set_maximum(self, maximum);
    lh_ui_progress_set_value(self, value);
    lh_ui_object_invalidate(lh_ui_progress_get_object_mut(self));
}

void
lh_ui_progress_change_value(lh_ui_progress_t *self, lh_u16_t value)
{
    if (value < lh_ui_progress_get_minimum(self))
    {
        value = lh_ui_progress_get_minimum(self);
    }
    if (value > lh_ui_progress_get_maximum(self))
    {
        value = lh_ui_progress_get_maximum(self);
    }
    if (lh_ui_progress_get_value(self) == value)
    {
        return;
    }
    lh_ui_progress_set_value(self, value);
    lh_ui_object_invalidate(lh_ui_progress_get_object_mut(self));
}

void
lh_ui_progress_change_vertical(lh_ui_progress_t *self, lh_bool_t vertical)
{
    vertical = vertical ? lh_bool_true : lh_bool_false;
    if (lh_ui_progress_is_vertical(self) == vertical)
    {
        return;
    }
    lh_ui_progress_set_vertical(self, vertical);
    lh_ui_object_invalidate(lh_ui_progress_get_object_mut(self));
}

lh_bool_t
lh_ui_progress_try_get_fill(const lh_ui_progress_t *self, const lh_math_rect_t *content,
                            lh_math_rect_t *fill)
{
    const lh_u32_t range = lh_cast_static(lh_u32_t, lh_ui_progress_get_maximum(self)) -
                           lh_ui_progress_get_minimum(self);
    const lh_u32_t current =
        lh_cast_static(lh_u32_t, lh_ui_progress_get_value(self)) - lh_ui_progress_get_minimum(self);
    const lh_bool_t vertical = lh_ui_progress_is_vertical(self);
    const lh_u32_t length =
        vertical ? lh_math_rect_get_height(content) : lh_math_rect_get_width(content);
    /* An empty range is a full bar: the value cannot be anywhere else. */
    const lh_u32_t filled = range == 0U ? length : current * length / range;

    if (filled == 0U)
    {
        return lh_bool_false;
    }
    if (!vertical)
    {
        lh_math_rect_init(fill, lh_math_rect_get_x(content), lh_math_rect_get_y(content),
                       lh_cast_static(lh_u16_t, filled), lh_math_rect_get_height(content));
        return lh_bool_true;
    }
    const lh_s32_t y = lh_cast_static(lh_s32_t, lh_math_rect_get_y(content)) +
                       lh_math_rect_get_height(content) - lh_cast_static(lh_s32_t, filled);

    if (!lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, y))
    {
        return lh_bool_false;
    }
    lh_math_rect_init(fill, lh_math_rect_get_x(content), lh_cast_static(lh_s16_t, y),
                   lh_math_rect_get_width(content), lh_cast_static(lh_u16_t, filled));
    return lh_bool_true;
}

void
lh_ui_progress_init(lh_ui_progress_t *self, const lh_math_rect_t *bounds, const lh_ui_style_t *style)
{
    lh_ui_object_init(lh_ui_progress_get_object_mut(self), bounds);
    lh_ui_object_set_class(lh_ui_progress_get_object_mut(self), &lh_ui_progress_class);
    lh_ui_object_change_style(lh_ui_progress_get_object_mut(self), style);
    lh_ui_progress_set_minimum(self, 0);
    lh_ui_progress_set_maximum(self, 100);
    lh_ui_progress_set_value(self, 0);
    lh_ui_progress_set_vertical(self, lh_bool_false);
}

void
lh_ui_progress_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                     const lh_math_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_progress_t *self = (const lh_ui_progress_t *)object;
    lh_math_rect_t content;

    if (!lh_ui_box_try_paint_object(painter, object, bounds, focused, &content))
    {
        return;
    }
    lh_math_rect_t fill;

    if (!lh_ui_progress_try_get_fill(self, &content, &fill))
    {
        return;
    }
    lh_u32_t foreground;

    lh_ui_style_get_colors(lh_ui_object_get_style(object),
                           lh_ui_object_get_style_state(object, focused), &foreground, lh_null);
    lh_ui_painter_fill_rect(painter, &fill, foreground);
}
