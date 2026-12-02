/** @file slider.c @brief Range slider with semantic-key and pointer support. */
#include <lh/ui/slider.h>

#include <lh/ui/scene.h>

static lh_bool_t
lh_ui_slider_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                     lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y);
static lh_ui_object_t *
lh_ui_slider_move_focus(lh_ui_object_t *scope, const lh_ui_object_t *focused, lh_u8_t direction);
static lh_bool_t
lh_ui_slider_direction(lh_ui_object_t *object, lh_u8_t direction);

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
lh_ui_slider_get_object(lh_ui_slider_t *self)
{
    return &self->object;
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

void
lh_ui_slider_set_value(lh_ui_slider_t *self, lh_u16_t value)
{
    if (value < self->minimum)
    {
        value = self->minimum;
    }
    if (value > self->maximum)
    {
        value = self->maximum;
    }
    if (self->value == value)
    {
        return;
    }
    self->value = value;
    lh_ui_object_invalidate(&self->object);
    if (self->changed != lh_null)
    {
        self->changed(self->context, self, value);
    }
}

void
lh_ui_slider_set_range(lh_ui_slider_t *self, lh_u16_t minimum, lh_u16_t maximum)
{
    lh_u16_t old_value = self->value;
    lh_bool_t range_changed;
    if (maximum < minimum)
    {
        maximum = minimum;
    }
    range_changed = (lh_bool_t)(self->minimum != minimum || self->maximum != maximum);
    self->minimum = minimum;
    self->maximum = maximum;
    if (old_value < minimum)
    {
        old_value = minimum;
    }
    if (old_value > maximum)
    {
        old_value = maximum;
    }
    if (range_changed && old_value == self->value)
    {
        lh_ui_object_invalidate(&self->object);
    }
    lh_ui_slider_set_value(self, old_value);
}

void
lh_ui_slider_set_step(lh_ui_slider_t *self, lh_u16_t step)
{
    if (step == 0)
    {
        step = 1;
    }
    self->step = step;
}

void
lh_ui_slider_set_vertical(lh_ui_slider_t *self, lh_bool_t vertical)
{
    vertical = vertical ? lh_bool_true : lh_bool_false;
    if (self->vertical == vertical)
    {
        return;
    }
    self->vertical = vertical;
    lh_ui_object_invalidate(&self->object);
}

void
lh_ui_slider_set_changed(lh_ui_slider_t *self, lh_ui_slider_changed_cb callback, void *context)
{
    self->changed = callback;
    self->context = context;
}

static lh_u16_t
lh_ui_slider_thumb_extent(lh_u16_t cross_extent)
{
    if (cross_extent == 0)
    {
        return 0;
    }
    return cross_extent < 8 ? cross_extent : 8;
}

void
lh_ui_slider_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                   const lh_ui_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_slider_t *self = (const lh_ui_slider_t *)object;
    const lh_ui_style_t *style = lh_ui_object_get_style(object);
    lh_ui_style_state_t state = lh_ui_object_get_style_state(object, focused);
    lh_u32_t foreground, background, range, current, thumb, travel, position;
    lh_u16_t width = lh_ui_rect_get_width(bounds), height = lh_ui_rect_get_height(bounds);
    lh_s32_t x = lh_ui_rect_get_x(bounds), y = lh_ui_rect_get_y(bounds);
    lh_ui_rect_t track, fill, knob;
    if (style == lh_null || width == 0 || height == 0)
    {
        return;
    }
    lh_ui_style_get_colors(style, state, &foreground, &background);
    range = (lh_u32_t)self->maximum - self->minimum;
    current = (lh_u32_t)self->value - self->minimum;

    if (self->vertical)
    {
        thumb = lh_ui_slider_thumb_extent(width);
        travel = height > thumb ? height - thumb : 0;
        position = range == 0 ? 0 : current * travel / range;
        lh_u16_t thickness = width / 4;
        if (thickness == 0)
        {
            thickness = 1;
        }
        lh_s32_t track_x = x + (width - thickness) / 2;
        lh_s32_t track_y = y + thumb / 2;
        lh_ui_rect_set(&track, (lh_s16_t)track_x, (lh_s16_t)track_y, thickness, travel);
        if (background != 0 && travel != 0)
        {
            lh_ui_painter_fill_rect(painter, &track, background);
        }
        if (foreground != 0 && position != 0)
        {
            lh_ui_rect_set(&fill, (lh_s16_t)track_x, (lh_s16_t)(track_y + travel - position),
                           thickness, position);
            lh_ui_painter_fill_rect(painter, &fill, foreground);
        }
        lh_ui_rect_set(&knob, (lh_s16_t)x, (lh_s16_t)(y + travel - position), thumb, thumb);
    }
    else
    {
        thumb = lh_ui_slider_thumb_extent(height);
        travel = width > thumb ? width - thumb : 0;
        position = range == 0 ? 0 : current * travel / range;
        lh_u16_t thickness = height / 4;
        if (thickness == 0)
        {
            thickness = 1;
        }
        lh_s32_t track_x = x + thumb / 2;
        lh_s32_t track_y = y + (height - thickness) / 2;
        lh_ui_rect_set(&track, (lh_s16_t)track_x, (lh_s16_t)track_y, travel, thickness);
        if (background != 0 && travel != 0)
        {
            lh_ui_painter_fill_rect(painter, &track, background);
        }
        if (foreground != 0 && position != 0)
        {
            lh_ui_rect_set(&fill, (lh_s16_t)track_x, (lh_s16_t)track_y, (lh_u16_t)position,
                           thickness);
            lh_ui_painter_fill_rect(painter, &fill, foreground);
        }
        lh_ui_rect_set(&knob, (lh_s16_t)(x + position), (lh_s16_t)(y + (height - thumb) / 2), thumb,
                       thumb);
    }
    if (foreground != 0 && thumb != 0)
    {
        lh_ui_painter_fill_rect(painter, &knob, foreground);
    }
}

static lh_bool_t
lh_ui_slider_direction(lh_ui_object_t *object, lh_u8_t direction)
{
    lh_ui_slider_t *self = (lh_ui_slider_t *)object;
    lh_bool_t increase;
    lh_u32_t value;
    if (!lh_ui_object_is_enabled(object))
    {
        return lh_bool_false;
    }
    if (self->vertical)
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
    value = self->value;
    if (increase)
    {
        value += self->step;
        if (value > self->maximum)
        {
            value = self->maximum;
        }
    }
    else
    {
        value = value > (lh_u32_t)self->minimum + self->step ? value - self->step : self->minimum;
    }
    lh_ui_slider_set_value(self, (lh_u16_t)value);
    return lh_bool_true;
}

static lh_ui_object_t *
lh_ui_slider_move_focus(lh_ui_object_t *scope, const lh_ui_object_t *focused, lh_u8_t direction)
{
    if (focused != scope)
    {
        return lh_null;
    }
    return lh_ui_slider_direction(scope, direction) ? scope : lh_null;
}

static void
lh_ui_slider_set_from_pointer(lh_ui_scene_t *scene, lh_ui_slider_t *self, lh_s16_t x, lh_s16_t y)
{
    lh_ui_rect_t bounds;
    lh_u16_t extent, thumb;
    lh_u32_t travel, offset, range, value;
    if (!lh_ui_scene_try_get_absolute_bounds(scene, &self->object, &bounds))
    {
        return;
    }
    extent = self->vertical ? lh_ui_rect_get_height(&bounds) : lh_ui_rect_get_width(&bounds);
    thumb = lh_ui_slider_thumb_extent(self->vertical ? lh_ui_rect_get_width(&bounds)
                                                     : lh_ui_rect_get_height(&bounds));
    travel = extent > thumb ? extent - thumb : 0;
    if (travel == 0)
    {
        value = self->minimum;
    }
    else
    {
        lh_s32_t point = self->vertical ? y : x;
        lh_s32_t origin = self->vertical ? lh_ui_rect_get_y(&bounds) : lh_ui_rect_get_x(&bounds);
        lh_s32_t position = point - origin - thumb / 2;
        if (position < 0)
        {
            position = 0;
        }
        if ((lh_u32_t)position > travel)
        {
            position = (lh_s32_t)travel;
        }
        offset = self->vertical ? travel - (lh_u32_t)position : (lh_u32_t)position;
        range = (lh_u32_t)self->maximum - self->minimum;
        value = self->minimum + (range == 0 ? 0 : (offset * range + travel / 2) / travel);
    }
    lh_ui_slider_set_value(self, (lh_u16_t)value);
}

static lh_bool_t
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
        self->dragging = lh_bool_true;
        self->drag_pointer_id = pointer_id;
        lh_ui_slider_set_from_pointer(scene, self, x, y);
        return lh_bool_true;
    }
    if (!self->dragging || self->drag_pointer_id != pointer_id)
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
        self->dragging = lh_bool_false;
        return lh_bool_true;
    }
    return lh_bool_false;
}

void
lh_ui_slider_init(lh_ui_slider_t *self, const lh_ui_rect_t *bounds, const lh_ui_style_t *style)
{
    lh_ui_object_init(&self->object, bounds);
    lh_ui_object_set_class(&self->object, &lh_ui_slider_class);
    lh_ui_object_set_style(&self->object, style);
    lh_ui_object_set_focusable(&self->object, lh_bool_true);
    self->minimum = 0;
    self->maximum = 100;
    self->value = 0;
    self->step = 1;
    self->changed = lh_null;
    self->context = lh_null;
    self->drag_pointer_id = 0;
    self->vertical = lh_bool_false;
    self->dragging = lh_bool_false;
}
