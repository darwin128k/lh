/** @file slider.c @brief Range slider with semantic-key and pointer support. */
#include <lh/ui/slider.h>

#include <lh/core/math.h>
#include <lh/core/util/addr.h>
#include <lh/ui/box.h>

static const lh_ui_object_class_t lh_ui_slider_class = {lh_ui_slider_paint,
                                                        lh_null,
                                                        lh_null,
                                                        lh_ui_slider_move_focus,
                                                        lh_ui_slider_pointer,
                                                        lh_null,
                                                        lh_null,
                                                        lh_null,
                                                        lh_null,
                                                        lh_null};

lh_ui_object_t *
lh_ui_slider_get_object_mut(lh_ui_slider_t *self)
{
    return &self->object;
}

const lh_ui_object_t *
lh_ui_slider_get_object(const lh_ui_slider_t *self)
{
    return &self->object;
}

const lh_ui_style_t *
lh_ui_slider_get_track_style(const lh_ui_slider_t *self)
{
    return self->track_style;
}

const lh_ui_style_t *
lh_ui_slider_get_thumb_style(const lh_ui_slider_t *self)
{
    return self->thumb_style;
}

void
lh_ui_slider_set_track_style(lh_ui_slider_t *self, const lh_ui_style_t *style)
{
    self->track_style = style;
}

void
lh_ui_slider_set_thumb_style(lh_ui_slider_t *self, const lh_ui_style_t *style)
{
    self->thumb_style = style;
}

lh_u16_t
lh_ui_slider_get_minimum(const lh_ui_slider_t *self)
{
    return self->minimum;
}

lh_u16_t
lh_ui_slider_get_maximum(const lh_ui_slider_t *self)
{
    return self->maximum;
}

lh_u16_t
lh_ui_slider_get_value(const lh_ui_slider_t *self)
{
    return self->value;
}

lh_u16_t
lh_ui_slider_get_step(const lh_ui_slider_t *self)
{
    return self->step;
}

lh_bool_t
lh_ui_slider_is_vertical(const lh_ui_slider_t *self)
{
    return self->vertical;
}

lh_bool_t
lh_ui_slider_is_dragging(const lh_ui_slider_t *self)
{
    return self->dragging;
}

lh_u16_t
lh_ui_slider_get_thumb_extent(lh_u16_t cross_extent)
{
    if (cross_extent == 0)
    {
        return 0;
    }
    return cross_extent < 8 ? cross_extent : 8;
}

void
lh_ui_slider_set_minimum(lh_ui_slider_t *self, lh_u16_t minimum)
{
    self->minimum = minimum;
}

void
lh_ui_slider_set_maximum(lh_ui_slider_t *self, lh_u16_t maximum)
{
    self->maximum = maximum;
}

lh_ui_slider_changed_cb
lh_ui_slider_get_changed(const lh_ui_slider_t *self)
{
    return self->changed;
}

void *
lh_ui_slider_get_context(const lh_ui_slider_t *self)
{
    return self->context;
}

void
lh_ui_slider_set_context(lh_ui_slider_t *self, void *context)
{
    self->context = context;
}

lh_u8_t
lh_ui_slider_get_drag_pointer_id(const lh_ui_slider_t *self)
{
    return self->drag_pointer_id;
}

void
lh_ui_slider_set_drag_pointer_id(lh_ui_slider_t *self, lh_u8_t drag_pointer_id)
{
    self->drag_pointer_id = drag_pointer_id;
}

void
lh_ui_slider_set_dragging(lh_ui_slider_t *self, lh_bool_t dragging)
{
    self->dragging = dragging;
}

void
lh_ui_slider_set_value(lh_ui_slider_t *self, lh_u16_t value)
{
    self->value = value;
}

void
lh_ui_slider_set_step(lh_ui_slider_t *self, lh_u16_t step)
{
    self->step = step;
}

void
lh_ui_slider_set_changed(lh_ui_slider_t *self, lh_ui_slider_changed_cb changed)
{
    self->changed = changed;
}

void
lh_ui_slider_set_vertical(lh_ui_slider_t *self, lh_bool_t vertical)
{
    self->vertical = vertical;
}

void
lh_ui_slider_get_content(const lh_ui_slider_t *self, const lh_math_rect_t *bounds,
                         lh_math_rect_t *content)
{
    const lh_ui_style_t *style = lh_ui_object_get_style(lh_ui_slider_get_object(self));

    if (lh_null_eq(style))
    {
        lh_math_rect_init(content, lh_math_rect_get_x(bounds), lh_math_rect_get_y(bounds),
                       lh_math_rect_get_width(bounds), lh_math_rect_get_height(bounds));
        return;
    }
    lh_ui_box_get_content(bounds, style, content);
}

lh_u16_t
lh_ui_slider_get_thumb_size(const lh_ui_slider_t *self, const lh_math_rect_t *content)
{
    return lh_ui_slider_get_thumb_extent(lh_ui_slider_is_vertical(self)
                                             ? lh_math_rect_get_width(content)
                                             : lh_math_rect_get_height(content));
}

lh_u32_t
lh_ui_slider_get_offset(const lh_ui_slider_t *self, lh_u32_t travel)
{
    const lh_u32_t range =
        lh_cast_static(lh_u32_t, lh_ui_slider_get_maximum(self)) - lh_ui_slider_get_minimum(self);
    const lh_u32_t current =
        lh_cast_static(lh_u32_t, lh_ui_slider_get_value(self)) - lh_ui_slider_get_minimum(self);

    return range == 0U ? 0U : current * travel / range;
}

void
lh_ui_slider_set_step_v(lh_ui_slider_t *self, lh_u16_t step)
{
    if (step == 0)
    {
        step = 1;
    }
    lh_ui_slider_set_step(self, step);
}

void
lh_ui_slider_change_value(lh_ui_slider_t *self, lh_u16_t value)
{
    if (value < lh_ui_slider_get_minimum(self))
    {
        value = lh_ui_slider_get_minimum(self);
    }
    if (value > lh_ui_slider_get_maximum(self))
    {
        value = lh_ui_slider_get_maximum(self);
    }
    if (lh_ui_slider_get_value(self) == value)
    {
        return;
    }
    lh_ui_slider_set_value(self, value);
    lh_ui_object_invalidate(lh_ui_slider_get_object_mut(self));
    if (lh_ui_slider_get_changed(self) != lh_null)
    {
        lh_ui_slider_get_changed(self)(lh_ui_slider_get_context(self), self, value);
    }
}

void
lh_ui_slider_change_vertical(lh_ui_slider_t *self, lh_bool_t vertical)
{
    vertical = vertical ? lh_bool_true : lh_bool_false;
    if (lh_ui_slider_is_vertical(self) == vertical)
    {
        return;
    }
    lh_ui_slider_set_vertical(self, vertical);
    lh_ui_object_invalidate(lh_ui_slider_get_object_mut(self));
}

void
lh_ui_slider_bind_changed(lh_ui_slider_t *self, lh_ui_slider_changed_cb callback, void *context)
{
    lh_ui_slider_set_changed(self, callback);
    lh_ui_slider_set_context(self, context);
}

void
lh_ui_slider_change_track_style(lh_ui_slider_t *self, const lh_ui_style_t *style)
{
    if (lh_ui_slider_get_track_style(self) == style)
    {
        return;
    }
    lh_ui_slider_set_track_style(self, style);
    lh_ui_object_invalidate(lh_ui_slider_get_object_mut(self));
}

void
lh_ui_slider_change_thumb_style(lh_ui_slider_t *self, const lh_ui_style_t *style)
{
    if (lh_ui_slider_get_thumb_style(self) == style)
    {
        return;
    }
    lh_ui_slider_set_thumb_style(self, style);
    lh_ui_object_invalidate(lh_ui_slider_get_object_mut(self));
}

void
lh_ui_slider_init(lh_ui_slider_t *self, const lh_math_rect_t *bounds, const lh_ui_style_t *style)
{
    lh_ui_object_init(lh_ui_slider_get_object_mut(self), bounds);
    lh_ui_object_set_class(lh_ui_slider_get_object_mut(self), &lh_ui_slider_class);
    lh_ui_object_change_style(lh_ui_slider_get_object_mut(self), style);
    lh_ui_object_set_focusable(lh_ui_slider_get_object_mut(self), lh_bool_true);
    lh_ui_slider_set_track_style(self, lh_null);
    lh_ui_slider_set_thumb_style(self, lh_null);
    lh_ui_slider_set_minimum(self, 0);
    lh_ui_slider_set_maximum(self, 100);
    lh_ui_slider_set_value(self, 0);
    lh_ui_slider_set_step(self, 1);
    lh_ui_slider_set_changed(self, lh_null);
    lh_ui_slider_set_context(self, lh_null);
    lh_ui_slider_set_drag_pointer_id(self, 0);
    lh_ui_slider_set_vertical(self, lh_bool_false);
    lh_ui_slider_set_dragging(self, lh_bool_false);
}

lh_u32_t
lh_ui_slider_get_travel(const lh_ui_slider_t *self, const lh_math_rect_t *content)
{
    const lh_u32_t extent = lh_ui_slider_is_vertical(self) ? lh_math_rect_get_height(content)
                                                           : lh_math_rect_get_width(content);
    const lh_u32_t thumb = lh_ui_slider_get_thumb_size(self, content);

    return extent > thumb ? extent - thumb : 0U;
}

void
lh_ui_slider_set_range(lh_ui_slider_t *self, lh_u16_t minimum, lh_u16_t maximum)
{
    lh_u16_t old_value = lh_ui_slider_get_value(self);
    if (maximum < minimum)
    {
        maximum = minimum;
    }
    lh_bool_t range_changed = (lh_bool_t)(lh_ui_slider_get_minimum(self) != minimum ||
                                          lh_ui_slider_get_maximum(self) != maximum);
    lh_ui_slider_set_minimum(self, minimum);
    lh_ui_slider_set_maximum(self, maximum);
    if (old_value < minimum)
    {
        old_value = minimum;
    }
    if (old_value > maximum)
    {
        old_value = maximum;
    }
    if (range_changed && old_value == lh_ui_slider_get_value(self))
    {
        lh_ui_object_invalidate(lh_ui_slider_get_object_mut(self));
    }
    lh_ui_slider_change_value(self, old_value);
}

lh_bool_t
lh_ui_slider_try_step(lh_ui_object_t *object, lh_u8_t direction)
{
    lh_ui_slider_t *self = (lh_ui_slider_t *)object;
    if (!lh_ui_object_is_enabled(object))
    {
        return lh_bool_false;
    }
    lh_bool_t increase;
    if (lh_ui_slider_is_vertical(self))
    {
        if (direction != LH_UI_INPUT_UP && direction != LH_UI_INPUT_DOWN)
        {
            return lh_bool_false;
        }
        increase = direction == LH_UI_INPUT_UP;
    }
    else
    {
        if (direction != LH_UI_INPUT_LEFT && direction != LH_UI_INPUT_RIGHT)
        {
            return lh_bool_false;
        }
        increase = direction == LH_UI_INPUT_RIGHT;
    }
    lh_u32_t value = lh_ui_slider_get_value(self);
    if (increase)
    {
        value += lh_ui_slider_get_step(self);
        if (value > lh_ui_slider_get_maximum(self))
        {
            value = lh_ui_slider_get_maximum(self);
        }
    }
    else
    {
        value = value > (lh_u32_t)lh_ui_slider_get_minimum(self) + lh_ui_slider_get_step(self)
                    ? value - lh_ui_slider_get_step(self)
                    : lh_ui_slider_get_minimum(self);
    }
    lh_ui_slider_change_value(self, (lh_u16_t)value);
    return lh_bool_true;
}

void
lh_ui_slider_get_parts(const lh_ui_slider_t *self, const lh_math_rect_t *content, lh_math_rect_t *track,
                       lh_math_rect_t *fill, lh_math_rect_t *thumb)
{
    const lh_s32_t x = lh_math_rect_get_x(content);
    const lh_s32_t y = lh_math_rect_get_y(content);
    const lh_u16_t width = lh_math_rect_get_width(content);
    const lh_u16_t height = lh_math_rect_get_height(content);
    const lh_u16_t size = lh_ui_slider_get_thumb_size(self, content);
    const lh_u32_t travel = lh_ui_slider_get_travel(self, content);
    const lh_u32_t offset = lh_ui_slider_get_offset(self, travel);

    if (lh_ui_slider_is_vertical(self))
    {
        const lh_u16_t thickness = lh_math_max(lh_cast_static(lh_u16_t, width / 4U), 1U);
        const lh_s32_t track_x = x + (width - thickness) / 2;
        const lh_s32_t track_y = lh_cast_static(lh_s32_t, y + size / 2U);

        lh_math_rect_init(track, lh_cast_static(lh_s16_t, track_x), lh_cast_static(lh_s16_t, track_y),
                       thickness, lh_cast_static(lh_u16_t, travel));
        lh_math_rect_init(
            fill, lh_cast_static(lh_s16_t, track_x),
            lh_cast_static(lh_s16_t, track_y + lh_cast_static(lh_s32_t, travel - offset)),
            thickness, lh_cast_static(lh_u16_t, offset));
        lh_math_rect_init(thumb, lh_cast_static(lh_s16_t, x),
                       lh_cast_static(lh_s16_t, y + lh_cast_static(lh_s32_t, travel - offset)),
                       size, size);
        return;
    }
    const lh_u16_t thickness = lh_math_max(lh_cast_static(lh_u16_t, height / 4U), 1U);
    const lh_s32_t track_x = lh_cast_static(lh_s32_t, x + size / 2U);
    const lh_s32_t track_y = y + (height - thickness) / 2;

    lh_math_rect_init(track, lh_cast_static(lh_s16_t, track_x), lh_cast_static(lh_s16_t, track_y),
                   lh_cast_static(lh_u16_t, travel), thickness);
    lh_math_rect_init(fill, lh_cast_static(lh_s16_t, track_x), lh_cast_static(lh_s16_t, track_y),
                   lh_cast_static(lh_u16_t, offset), thickness);
    lh_math_rect_init(thumb, lh_cast_static(lh_s16_t, x + lh_cast_static(lh_s32_t, offset)),
                   lh_cast_static(lh_s16_t, y + (height - size) / 2), size, size);
}

void
lh_ui_slider_set_from_pointer(lh_ui_scene_t *scene, lh_ui_slider_t *self, lh_s16_t x, lh_s16_t y)
{
    lh_math_rect_t bounds;

    if (!lh_ui_scene_try_get_absolute_bounds(scene, lh_ui_slider_get_object_mut(self), &bounds))
    {
        return;
    }
    /* The parts lie in the content, so the pointer is measured there too: the
       thumb's centre follows it exactly as the paint puts it. */
    lh_math_rect_t content;

    lh_ui_slider_get_content(self, &bounds, &content);
    const lh_u16_t thumb = lh_ui_slider_get_thumb_size(self, &content);
    const lh_u32_t travel = lh_ui_slider_get_travel(self, &content);
    lh_u32_t value;

    if (travel == 0)
    {
        value = lh_ui_slider_get_minimum(self);
    }
    else
    {
        lh_s32_t point = lh_ui_slider_is_vertical(self) ? y : x;
        lh_s32_t origin = lh_ui_slider_is_vertical(self) ? lh_math_rect_get_y(&content)
                                                         : lh_math_rect_get_x(&content);
        lh_s32_t position = point - origin - thumb / 2;
        if (position < 0)
        {
            position = 0;
        }
        if ((lh_u32_t)position > travel)
        {
            position = (lh_s32_t)travel;
        }
        const lh_u32_t offset =
            lh_ui_slider_is_vertical(self) ? travel - (lh_u32_t)position : (lh_u32_t)position;
        const lh_u32_t range =
            (lh_u32_t)lh_ui_slider_get_maximum(self) - lh_ui_slider_get_minimum(self);
        value = lh_ui_slider_get_minimum(self) +
                (range == 0 ? 0 : (offset * range + travel / 2) / travel);
    }
    lh_ui_slider_change_value(self, (lh_u16_t)value);
}

lh_ui_object_t *
lh_ui_slider_move_focus(lh_ui_object_t *scope, const lh_ui_object_t *focused, lh_u8_t direction)
{
    if (focused != scope)
    {
        return lh_null;
    }
    return lh_ui_slider_try_step(scope, direction) ? scope : lh_null;
}

void
lh_ui_slider_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                   const lh_math_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_slider_t *self = (const lh_ui_slider_t *)object;
    lh_math_rect_t content;

    if (!lh_ui_box_try_paint_object(painter, object, bounds, focused, &content) ||
        lh_math_rect_is_empty(&content))
    {
        return;
    }
    const lh_ui_style_state_t state = lh_ui_object_get_style_state(object, focused);
    const lh_ui_style_t *track_style = lh_ui_slider_get_track_style(self);
    const lh_ui_style_t *thumb_style = lh_ui_slider_get_thumb_style(self);
    lh_math_rect_t track;
    lh_math_rect_t fill;
    lh_math_rect_t thumb;

    lh_ui_slider_get_parts(self, &content, &track, &fill, &thumb);
    if (!lh_null_eq(track_style))
    {
        lh_u32_t filled;

        if (!lh_math_rect_is_empty(&track))
        {
            lh_ui_box_paint(painter, &track, track_style, state, lh_bool_false);
        }
        lh_ui_style_get_colors(track_style, state, &filled, lh_null);
        if (filled != 0U && !lh_math_rect_is_empty(&fill))
        {
            lh_ui_painter_fill_rect(painter, &fill, filled);
        }
    }
    if (!lh_null_eq(thumb_style) && !lh_math_rect_is_empty(&thumb))
    {
        lh_ui_box_paint(painter, &thumb, thumb_style, state, lh_bool_false);
    }
}

lh_bool_t
lh_ui_slider_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                     lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
{
    lh_ui_slider_t *self = (lh_ui_slider_t *)object;
    (void)target;
    if (!lh_ui_object_is_enabled(object))
    {
        return lh_bool_false;
    }
    if (action == LH_UI_POINTER_DOWN)
    {
        lh_ui_slider_set_dragging(self, lh_bool_true);
        lh_ui_slider_set_drag_pointer_id(self, pointer_id);
        lh_ui_slider_set_from_pointer(scene, self, x, y);
        return lh_bool_true;
    }
    if (!lh_ui_slider_is_dragging(self) || lh_ui_slider_get_drag_pointer_id(self) != pointer_id)
    {
        return lh_bool_false;
    }
    if (action == LH_UI_POINTER_MOVE)
    {
        lh_ui_slider_set_from_pointer(scene, self, x, y);
        return lh_bool_true;
    }
    if (action == LH_UI_POINTER_UP || action == LH_UI_POINTER_CANCEL)
    {
        lh_ui_slider_set_dragging(self, lh_bool_false);
        return lh_bool_true;
    }
    return lh_bool_false;
}
