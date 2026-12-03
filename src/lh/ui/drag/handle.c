/**
 * @file handle.c
 * @brief Implementation of `lh/ui/drag/handle.h`.
 */

#include <lh/ui/drag/handle.h>

#include <lh/core/math.h>
#include <lh/ui/box.h>

static const lh_ui_object_class_t lh_ui_drag_handle_class = {lh_ui_box_paint_object,
                                                             lh_ui_box_arrange_fill,
                                                             lh_null,
                                                             lh_null,
                                                             lh_ui_drag_handle_pointer,
                                                             lh_null,
                                                             lh_null,
                                                             lh_null,
                                                             lh_null,
                                                             lh_null};

lh_ui_object_t *
lh_ui_drag_handle_get_object_mut(lh_ui_drag_handle_t *self)
{
    return &self->object;
}

const lh_ui_object_t *
lh_ui_drag_handle_get_object(const lh_ui_drag_handle_t *self)
{
    return &self->object;
}

lh_ui_object_t *
lh_ui_drag_handle_get_target_mut(const lh_ui_drag_handle_t *self)
{
    return self->target;
}

void
lh_ui_drag_handle_set_target(lh_ui_drag_handle_t *self, lh_ui_object_t *target)
{
    self->target = target;
}

lh_s16_t
lh_ui_drag_handle_get_pointer_x(const lh_ui_drag_handle_t *self)
{
    return self->pointer_x;
}

void
lh_ui_drag_handle_set_pointer_x(lh_ui_drag_handle_t *self, lh_s16_t pointer_x)
{
    self->pointer_x = pointer_x;
}

lh_s16_t
lh_ui_drag_handle_get_pointer_y(const lh_ui_drag_handle_t *self)
{
    return self->pointer_y;
}

void
lh_ui_drag_handle_set_pointer_y(lh_ui_drag_handle_t *self, lh_s16_t pointer_y)
{
    self->pointer_y = pointer_y;
}

lh_u8_t
lh_ui_drag_handle_get_pointer_id(const lh_ui_drag_handle_t *self)
{
    return self->pointer_id;
}

void
lh_ui_drag_handle_set_pointer_id(lh_ui_drag_handle_t *self, lh_u8_t pointer_id)
{
    self->pointer_id = pointer_id;
}

lh_bool_t
lh_ui_drag_handle_is_dragging(const lh_ui_drag_handle_t *self)
{
    return self->dragging;
}

void
lh_ui_drag_handle_set_dragging(lh_ui_drag_handle_t *self, lh_bool_t dragging)
{
    self->dragging = dragging;
}

void
lh_ui_drag_handle_move_target(lh_ui_drag_handle_t *self, lh_s32_t dx, lh_s32_t dy)
{
    lh_ui_object_t *target = lh_ui_drag_handle_get_target_mut(self);
    const lh_math_rect_t *current = lh_ui_object_get_bounds(target);
    const lh_s32_t x = lh_math_clamp(lh_math_rect_get_x(current) + dx, LH_S16_T_MIN, LH_S16_T_MAX);
    const lh_s32_t y = lh_math_clamp(lh_math_rect_get_y(current) + dy, LH_S16_T_MIN, LH_S16_T_MAX);
    lh_math_rect_t moved;

    lh_math_rect_init(&moved, lh_cast_static(lh_s16_t, x), lh_cast_static(lh_s16_t, y),
                   lh_math_rect_get_width(current), lh_math_rect_get_height(current));
    lh_ui_object_set_layout_bounds(target, &moved);
}

void
lh_ui_drag_handle_init(lh_ui_drag_handle_t *self, const lh_math_rect_t *bounds,
                       lh_ui_object_t *target)
{
    lh_ui_object_init(lh_ui_drag_handle_get_object_mut(self), bounds);
    lh_ui_object_set_class(lh_ui_drag_handle_get_object_mut(self), &lh_ui_drag_handle_class);
    lh_ui_drag_handle_set_target(self, target);
    lh_ui_drag_handle_set_pointer_x(self, 0);
    lh_ui_drag_handle_set_pointer_y(self, 0);
    lh_ui_drag_handle_set_pointer_id(self, 0);
    lh_ui_drag_handle_set_dragging(self, lh_bool_false);
}

lh_bool_t
lh_ui_drag_handle_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                          lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
{
    lh_ui_drag_handle_t *self = (lh_ui_drag_handle_t *)object;

    (void)scene;
    if (action == LH_UI_POINTER_DOWN)
    {
        /* A press on a child that takes the pointer (a button) is the child's. */
        if (target != object || lh_null_eq(lh_ui_drag_handle_get_target_mut(self)))
        {
            return lh_bool_false;
        }
        lh_ui_drag_handle_set_dragging(self, lh_bool_true);
        lh_ui_drag_handle_set_pointer_id(self, pointer_id);
        lh_ui_drag_handle_set_pointer_x(self, x);
        lh_ui_drag_handle_set_pointer_y(self, y);
        return lh_bool_true;
    }
    if (!lh_ui_drag_handle_is_dragging(self) ||
        lh_ui_drag_handle_get_pointer_id(self) != pointer_id)
    {
        return lh_bool_false;
    }
    if (action == LH_UI_POINTER_MOVE)
    {
        lh_ui_drag_handle_move_target(self, x - lh_ui_drag_handle_get_pointer_x(self),
                                      y - lh_ui_drag_handle_get_pointer_y(self));
        lh_ui_drag_handle_set_pointer_x(self, x);
        lh_ui_drag_handle_set_pointer_y(self, y);
        return lh_bool_true;
    }
    if (action == LH_UI_POINTER_UP || action == LH_UI_POINTER_CANCEL)
    {
        lh_ui_drag_handle_set_dragging(self, lh_bool_false);
        return lh_bool_true;
    }
    return lh_bool_false;
}
