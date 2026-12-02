/** @file progress.c @brief Range-backed progress meter. */

#include <lh/ui/progress.h>

#include <lh/core/util/addr.h>
#include <lh/core/util/interval.h>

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

void
lh_ui_progress_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                     const lh_ui_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_progress_t *self = (const lh_ui_progress_t *)object;
    const lh_ui_style_t *style = lh_ui_object_get_style(object);
    lh_ui_style_state_t state =
        lh_ui_object_is_enabled(object) ? LH_UI_STYLE_STATE_NORMAL : LH_UI_STYLE_STATE_DISABLED;
    lh_u32_t foreground, background, filled;
    lh_u32_t range = (lh_u32_t)lh_ui_progress_get_maximum(self) - lh_ui_progress_get_minimum(self);
    lh_u32_t current = (lh_u32_t)lh_ui_progress_get_value(self) - lh_ui_progress_get_minimum(self);
    lh_ui_rect_t fill;
    (void)focused;
    if (style == lh_null)
    {
        return;
    }

    lh_ui_style_get_colors(style, state, &foreground, &background);
    if (background != 0)
    {
        lh_ui_painter_fill_rect(painter, bounds, background);
    }
    if (range == 0)
    {
        filled = lh_ui_progress_is_vertical(self) ? lh_ui_rect_get_height(bounds)
                                                  : lh_ui_rect_get_width(bounds);
    }
    else if (lh_ui_progress_is_vertical(self))
    {
        filled = (current * lh_ui_rect_get_height(bounds)) / range;
    }
    else
    {
        filled = (current * lh_ui_rect_get_width(bounds)) / range;
    }
    if (filled == 0)
    {
        return;
    }

    if (lh_ui_progress_is_vertical(self))
    {
        lh_s32_t y = (lh_s32_t)lh_ui_rect_get_y(bounds) + lh_ui_rect_get_height(bounds) - filled;
        if (!lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, y))
        {
            return;
        }
        lh_ui_rect_set(&fill, lh_ui_rect_get_x(bounds), (lh_s16_t)y, lh_ui_rect_get_width(bounds),
                       (lh_u16_t)filled);
    }
    else
    {
        lh_ui_rect_set(&fill, lh_ui_rect_get_x(bounds), lh_ui_rect_get_y(bounds), (lh_u16_t)filled,
                       lh_ui_rect_get_height(bounds));
    }
    lh_ui_painter_fill_rect(painter, &fill, foreground);
}

void
lh_ui_progress_init(lh_ui_progress_t *self, const lh_ui_rect_t *bounds, const lh_ui_style_t *style)
{
    lh_ui_object_init(lh_ui_progress_get_object_mut(self), bounds);
    lh_ui_object_set_class(lh_ui_progress_get_object_mut(self), &lh_ui_progress_class);
    lh_ui_object_change_style(lh_ui_progress_get_object_mut(self), style);
    lh_ui_progress_set_minimum(self, 0);
    lh_ui_progress_set_maximum(self, 100);
    lh_ui_progress_set_value(self, 0);
    lh_ui_progress_set_vertical(self, lh_bool_false);
}
