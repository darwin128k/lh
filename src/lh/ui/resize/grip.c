/**
 * @file grip.c
 * @brief Implementation of `lh/ui/resize/grip.h`.
 */

#include <lh/ui/resize/grip.h>

#include <lh/core/math.h>
#include <lh/core/util/interval.h>
#include <lh/core/util/ptr.h>
#include <lh/ui/box.h>

/** The size a grip prefers, and the extent its dots take from the corner. */
#define LH_UI_RESIZE_GRIP_SIZE 8U
#define LH_UI_RESIZE_GRIP_DOTS 7U

static const lh_ui_object_class_t lh_ui_resize_grip_class = {lh_ui_resize_grip_paint,
                                                             lh_null,
                                                             lh_null,
                                                             lh_null,
                                                             lh_ui_resize_grip_pointer,
                                                             lh_null,
                                                             lh_null,
                                                             lh_null,
                                                             lh_null,
                                                             lh_null};

lh_ui_object_t *
lh_ui_resize_grip_get_object_mut(lh_ui_resize_grip_t *self)
{
    return &self->object;
}

const lh_ui_object_t *
lh_ui_resize_grip_get_object(const lh_ui_resize_grip_t *self)
{
    return &self->object;
}

lh_ui_object_t *
lh_ui_resize_grip_get_target_mut(const lh_ui_resize_grip_t *self)
{
    return self->target;
}

void
lh_ui_resize_grip_set_target(lh_ui_resize_grip_t *self, lh_ui_object_t *target)
{
    self->target = target;
}

lh_s16_t
lh_ui_resize_grip_get_pointer_x(const lh_ui_resize_grip_t *self)
{
    return self->pointer_x;
}

void
lh_ui_resize_grip_set_pointer_x(lh_ui_resize_grip_t *self, lh_s16_t pointer_x)
{
    self->pointer_x = pointer_x;
}

lh_s16_t
lh_ui_resize_grip_get_pointer_y(const lh_ui_resize_grip_t *self)
{
    return self->pointer_y;
}

void
lh_ui_resize_grip_set_pointer_y(lh_ui_resize_grip_t *self, lh_s16_t pointer_y)
{
    self->pointer_y = pointer_y;
}

lh_u16_t
lh_ui_resize_grip_get_start_width(const lh_ui_resize_grip_t *self)
{
    return self->start_width;
}

void
lh_ui_resize_grip_set_start_width(lh_ui_resize_grip_t *self, lh_u16_t start_width)
{
    self->start_width = start_width;
}

lh_u16_t
lh_ui_resize_grip_get_start_height(const lh_ui_resize_grip_t *self)
{
    return self->start_height;
}

void
lh_ui_resize_grip_set_start_height(lh_ui_resize_grip_t *self, lh_u16_t start_height)
{
    self->start_height = start_height;
}

lh_u16_t
lh_ui_resize_grip_get_minimum_width(const lh_ui_resize_grip_t *self)
{
    return self->minimum_width;
}

void
lh_ui_resize_grip_set_minimum_width(lh_ui_resize_grip_t *self, lh_u16_t minimum_width)
{
    self->minimum_width = minimum_width;
}

lh_u16_t
lh_ui_resize_grip_get_minimum_height(const lh_ui_resize_grip_t *self)
{
    return self->minimum_height;
}

void
lh_ui_resize_grip_set_minimum_height(lh_ui_resize_grip_t *self, lh_u16_t minimum_height)
{
    self->minimum_height = minimum_height;
}

lh_u8_t
lh_ui_resize_grip_get_pointer_id(const lh_ui_resize_grip_t *self)
{
    return self->pointer_id;
}

void
lh_ui_resize_grip_set_pointer_id(lh_ui_resize_grip_t *self, lh_u8_t pointer_id)
{
    self->pointer_id = pointer_id;
}

lh_bool_t
lh_ui_resize_grip_is_resizing(const lh_ui_resize_grip_t *self)
{
    return self->resizing;
}

void
lh_ui_resize_grip_set_resizing(lh_ui_resize_grip_t *self, lh_bool_t resizing)
{
    self->resizing = resizing;
}

void
lh_ui_resize_grip_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                        const lh_math_rect_t *bounds, lh_bool_t focused)
{
    lh_math_rect_t content;

    if (!lh_ui_box_try_paint_object(painter, object, bounds, focused, &content) ||
        lh_math_rect_get_width(&content) < LH_UI_RESIZE_GRIP_DOTS ||
        lh_math_rect_get_height(&content) < LH_UI_RESIZE_GRIP_DOTS)
    {
        return;
    }
    lh_u32_t foreground;

    lh_ui_style_get_colors(lh_ui_object_get_style(object),
                           lh_ui_object_get_style_state(object, focused), &foreground, lh_null);
    const lh_s32_t right = lh_math_rect_get_x(&content) + lh_math_rect_get_width(&content);
    const lh_s32_t bottom = lh_math_rect_get_y(&content) + lh_math_rect_get_height(&content);

    /* Three dots on the diagonal: 7, 5 and 3 pixels in from the corner. */
    for (lh_s32_t step = 0; step < 3; ++step)
    {
        const lh_s32_t x = right - 7 + step * 2;
        const lh_s32_t y = bottom - 3 - step * 2;
        lh_math_rect_t dot;

        if (!lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, x) ||
            !lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, y))
        {
            continue;
        }
        lh_math_rect_init(&dot, lh_cast_static(lh_s16_t, x), lh_cast_static(lh_s16_t, y), 2U, 2U);
        lh_ui_painter_fill_rect(painter, &dot, foreground);
    }
}

void
lh_ui_resize_grip_set_minimum_size(lh_ui_resize_grip_t *self, lh_u16_t width, lh_u16_t height)
{
    lh_ui_resize_grip_set_minimum_width(self, lh_math_max(width, 1U));
    lh_ui_resize_grip_set_minimum_height(self, lh_math_max(height, 1U));
}

void
lh_ui_resize_grip_get_size_for(const lh_ui_resize_grip_t *self, lh_s16_t x, lh_s16_t y,
                               lh_u16_t *width, lh_u16_t *height)
{
    const lh_s32_t wide = lh_cast_static(lh_s32_t, lh_ui_resize_grip_get_start_width(self)) + x -
                          lh_ui_resize_grip_get_pointer_x(self);
    const lh_s32_t tall = lh_cast_static(lh_s32_t, lh_ui_resize_grip_get_start_height(self)) + y -
                          lh_ui_resize_grip_get_pointer_y(self);

    lh_ptr_deref(width) = lh_cast_static(
        lh_u16_t,
        lh_math_clamp(wide, lh_cast_static(lh_s32_t, lh_ui_resize_grip_get_minimum_width(self)),
                      lh_cast_static(lh_s32_t, LH_U16_T_MAX)));
    lh_ptr_deref(height) = lh_cast_static(
        lh_u16_t,
        lh_math_clamp(tall, lh_cast_static(lh_s32_t, lh_ui_resize_grip_get_minimum_height(self)),
                      lh_cast_static(lh_s32_t, LH_U16_T_MAX)));
}

lh_bool_t
lh_ui_resize_grip_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                          lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
{
    lh_ui_resize_grip_t *self = (lh_ui_resize_grip_t *)object;
    lh_ui_object_t *resized = lh_ui_resize_grip_get_target_mut(self);

    if (action == LH_UI_POINTER_DOWN)
    {
        if (target != object || lh_null_eq(resized))
        {
            return lh_bool_false;
        }
        lh_ui_resize_grip_set_resizing(self, lh_bool_true);
        lh_ui_resize_grip_set_pointer_id(self, pointer_id);
        lh_ui_resize_grip_set_pointer_x(self, x);
        lh_ui_resize_grip_set_pointer_y(self, y);
        lh_ui_resize_grip_set_start_width(self,
                                          lh_math_rect_get_width(lh_ui_object_get_bounds(resized)));
        lh_ui_resize_grip_set_start_height(self,
                                           lh_math_rect_get_height(lh_ui_object_get_bounds(resized)));
        return lh_bool_true;
    }
    if (!lh_ui_resize_grip_is_resizing(self) ||
        lh_ui_resize_grip_get_pointer_id(self) != pointer_id)
    {
        return lh_bool_false;
    }
    if (action == LH_UI_POINTER_MOVE)
    {
        const lh_math_rect_t *current = lh_ui_object_get_bounds(resized);
        lh_u16_t width;
        lh_u16_t height;
        lh_math_rect_t next;

        lh_ui_resize_grip_get_size_for(self, x, y, &width, &height);
        lh_math_rect_init(&next, lh_math_rect_get_x(current), lh_math_rect_get_y(current), width, height);
        lh_ui_object_set_bounds(resized, &next);
        lh_ui_scene_layout(scene);
        return lh_bool_true;
    }
    if (action == LH_UI_POINTER_UP || action == LH_UI_POINTER_CANCEL)
    {
        lh_ui_resize_grip_set_resizing(self, lh_bool_false);
        return lh_bool_true;
    }
    return lh_bool_false;
}

void
lh_ui_resize_grip_init(lh_ui_resize_grip_t *self, const lh_math_rect_t *bounds,
                       lh_ui_object_t *target)
{
    lh_ui_object_init(lh_ui_resize_grip_get_object_mut(self), bounds);
    lh_ui_object_set_class(lh_ui_resize_grip_get_object_mut(self), &lh_ui_resize_grip_class);
    lh_ui_object_set_preferred_size(lh_ui_resize_grip_get_object_mut(self), LH_UI_RESIZE_GRIP_SIZE,
                                    LH_UI_RESIZE_GRIP_SIZE);
    lh_ui_resize_grip_set_target(self, target);
    lh_ui_resize_grip_set_pointer_x(self, 0);
    lh_ui_resize_grip_set_pointer_y(self, 0);
    lh_ui_resize_grip_set_start_width(self, 0);
    lh_ui_resize_grip_set_start_height(self, 0);
    lh_ui_resize_grip_set_minimum_size(self, 1U, 1U);
    lh_ui_resize_grip_set_pointer_id(self, 0);
    lh_ui_resize_grip_set_resizing(self, lh_bool_false);
}
