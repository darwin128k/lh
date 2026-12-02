/** @file view.c @brief Generic axis-configurable scrolling UI container. */
#include <lh/ui/scroll/view.h>

#include <lh/core/util/addr.h>
#include <lh/core/math.h>

lh_u16_t
lh_ui_scroll_view_get_content_extent(const lh_ui_scroll_view_t *self)
{
    return self->content_extent;
}

lh_u16_t
lh_ui_scroll_view_get_offset(const lh_ui_scroll_view_t *self)
{
    return self->scroll_offset;
}

const lh_ui_linear_layout_t *
lh_ui_scroll_view_get_layout(const lh_ui_scroll_view_t *self)
{
    return lh_addr_of(self->layout);
}

lh_ui_linear_layout_t *
lh_ui_scroll_view_get_layout_mut(lh_ui_scroll_view_t *self)
{
    return lh_addr_of(self->layout);
}

void
lh_ui_scroll_view_set_scroll_offset(lh_ui_scroll_view_t *self, lh_u16_t scroll_offset)
{
    self->scroll_offset = scroll_offset;
}

const lh_s16_t *
lh_ui_scroll_view_get_pointer_start_x(const lh_ui_scroll_view_t *self)
{
    return self->pointer_start_x;
}

lh_s16_t *
lh_ui_scroll_view_get_pointer_start_x_mut(lh_ui_scroll_view_t *self)
{
    return self->pointer_start_x;
}

const lh_s16_t *
lh_ui_scroll_view_get_pointer_start_y(const lh_ui_scroll_view_t *self)
{
    return self->pointer_start_y;
}

lh_s16_t *
lh_ui_scroll_view_get_pointer_start_y_mut(lh_ui_scroll_view_t *self)
{
    return self->pointer_start_y;
}

const lh_s16_t *
lh_ui_scroll_view_get_pointer_last_position(const lh_ui_scroll_view_t *self)
{
    return self->pointer_last_position;
}

lh_s16_t *
lh_ui_scroll_view_get_pointer_last_position_mut(lh_ui_scroll_view_t *self)
{
    return self->pointer_last_position;
}

const lh_u8_t *
lh_ui_scroll_view_get_pointer_ids(const lh_ui_scroll_view_t *self)
{
    return self->pointer_ids;
}

lh_u8_t *
lh_ui_scroll_view_get_pointer_ids_mut(lh_ui_scroll_view_t *self)
{
    return self->pointer_ids;
}

const lh_u8_t *
lh_ui_scroll_view_get_pointer_active(const lh_ui_scroll_view_t *self)
{
    return self->pointer_active;
}

lh_u8_t *
lh_ui_scroll_view_get_pointer_active_mut(lh_ui_scroll_view_t *self)
{
    return self->pointer_active;
}

const lh_u8_t *
lh_ui_scroll_view_get_pointer_dragging(const lh_ui_scroll_view_t *self)
{
    return self->pointer_dragging;
}

lh_u8_t *
lh_ui_scroll_view_get_pointer_dragging_mut(lh_ui_scroll_view_t *self)
{
    return self->pointer_dragging;
}

void
lh_ui_scroll_view_set_content_extent(lh_ui_scroll_view_t *self, lh_u16_t content_extent)
{
    self->content_extent = content_extent;
}

lh_u8_t
lh_ui_scroll_view_get_pointer_slot(const lh_ui_scroll_view_t *self, lh_u8_t pointer_id)
{
    lh_u8_t i;
    for (i = 0; i < LH_UI_SCENE_POINTER_CAPACITY; ++i)
    {
        if (lh_ui_scroll_view_get_pointer_active(self)[i] &&
            lh_ui_scroll_view_get_pointer_ids(self)[i] == pointer_id)
        {
            return i;
        }
    }
    return LH_UI_SCENE_POINTER_CAPACITY;
}

lh_u8_t
lh_ui_scroll_view_find_free_pointer_slot(const lh_ui_scroll_view_t *self)
{
    lh_u8_t i;
    for (i = 0; i < LH_UI_SCENE_POINTER_CAPACITY; ++i)
    {
        if (!lh_ui_scroll_view_get_pointer_active(self)[i])
        {
            return i;
        }
    }
    return LH_UI_SCENE_POINTER_CAPACITY;
}

lh_ui_object_t *
lh_ui_scroll_view_get_object_mut(lh_ui_scroll_view_t *self)
{
    return lh_ui_linear_layout_get_object_mut(lh_ui_scroll_view_get_layout_mut(self));
}

const lh_ui_object_t *
lh_ui_scroll_view_get_object_const(const lh_ui_scroll_view_t *self)
{
    return lh_ui_linear_layout_get_object(lh_ui_scroll_view_get_layout(self));
}

lh_ui_layout_direction_t
lh_ui_scroll_view_get_direction(const lh_ui_scroll_view_t *self)
{
    return lh_ui_linear_layout_get_direction(lh_ui_scroll_view_get_layout(self));
}

lh_u16_t
lh_ui_scroll_view_get_gap(const lh_ui_scroll_view_t *self)
{
    return lh_ui_linear_layout_get_gap(lh_ui_scroll_view_get_layout(self));
}

void
lh_ui_scroll_view_get_padding(const lh_ui_scroll_view_t *self, lh_u16_t *top, lh_u16_t *right,
                              lh_u16_t *bottom, lh_u16_t *left)
{
    if (top != lh_null)
    {
        *top = lh_ui_linear_layout_get_padding_top(lh_ui_scroll_view_get_layout(self));
    }
    if (right != lh_null)
    {
        *right = lh_ui_linear_layout_get_padding_right(lh_ui_scroll_view_get_layout(self));
    }
    if (bottom != lh_null)
    {
        *bottom = lh_ui_linear_layout_get_padding_bottom(lh_ui_scroll_view_get_layout(self));
    }
    if (left != lh_null)
    {
        *left = lh_ui_linear_layout_get_padding_left(lh_ui_scroll_view_get_layout(self));
    }
}

void
lh_ui_scroll_view_set_gap(lh_ui_scroll_view_t *self, lh_u16_t gap)
{
    lh_ui_linear_layout_change_gap(lh_ui_scroll_view_get_layout_mut(self), gap);
}

void
lh_ui_scroll_view_set_padding(lh_ui_scroll_view_t *self, lh_u16_t top, lh_u16_t right,
                              lh_u16_t bottom, lh_u16_t left)
{
    lh_ui_linear_layout_set_padding(lh_ui_scroll_view_get_layout_mut(self), top, right, bottom,
                                    left);
}

static const lh_ui_object_class_t lh_ui_scroll_view_class = {lh_null,
                                                             lh_ui_scroll_view_arrange_object,
                                                             lh_null,
                                                             lh_null,
                                                             lh_ui_scroll_view_pointer,
                                                             lh_ui_scroll_view_pointer_intercept,
                                                             lh_ui_scroll_view_focus_child,
                                                             lh_null,
                                                             lh_null,
                                                             lh_null};

void
lh_ui_scroll_view_sync_children_offset(lh_ui_scroll_view_t *self)
{
    lh_s16_t offset = (lh_s16_t)(0 - (lh_s32_t)lh_ui_scroll_view_get_offset(self));
    lh_ui_object_t *object = lh_ui_scroll_view_get_object_mut(self);
    lh_ui_object_change_children_offset(
        object, offset, (lh_bool_t)(lh_ui_scroll_view_get_direction(self) == LH_UI_LAYOUT_ROW));
}

lh_u16_t
lh_ui_scroll_view_get_max_offset(const lh_ui_scroll_view_t *self)
{
    const lh_ui_object_t *object = lh_ui_scroll_view_get_object_const(self);
    lh_s32_t maximum;
    lh_bool_t horizontal = (lh_bool_t)(lh_ui_scroll_view_get_direction(self) == LH_UI_LAYOUT_ROW);

    if (lh_ui_scroll_view_get_content_extent(self) == 0)
    {
        return 0;
    }
    maximum =
        (lh_s32_t)lh_ui_scroll_view_get_content_extent(self) +
        (horizontal ? lh_ui_linear_layout_get_padding_right(lh_ui_scroll_view_get_layout(self))
                    : lh_ui_linear_layout_get_padding_bottom(lh_ui_scroll_view_get_layout(self))) -
        (horizontal ? lh_ui_rect_get_width(lh_ui_object_get_bounds(object))
                    : lh_ui_rect_get_height(lh_ui_object_get_bounds(object)));
    if (maximum < 0)
    {
        return 0;
    }
    maximum = lh_math_min(maximum, LH_S16_T_MAX);
    return (lh_u16_t)maximum;
}

lh_bool_t
lh_ui_scroll_view_is_dragging(const lh_ui_scroll_view_t *self, lh_u8_t pointer_id)
{
    lh_u8_t slot = lh_ui_scroll_view_get_pointer_slot(self, pointer_id);
    return slot == LH_UI_SCENE_POINTER_CAPACITY
               ? lh_bool_false
               : lh_ui_scroll_view_get_pointer_dragging(self)[slot];
}

void
lh_ui_scroll_view_init(lh_ui_scroll_view_t *self, const lh_ui_rect_t *bounds, lh_u16_t gap)
{
    lh_ui_linear_layout_init(lh_ui_scroll_view_get_layout_mut(self), bounds, LH_UI_LAYOUT_COLUMN,
                             gap);
    lh_ui_scroll_view_set_scroll_offset(self, 0);
    lh_ui_scroll_view_set_content_extent(self, 0);
    for (lh_u8_t i = 0; i < LH_UI_SCENE_POINTER_CAPACITY; ++i)
    {
        lh_ui_scroll_view_get_pointer_start_x_mut(self)[i] = 0;
        lh_ui_scroll_view_get_pointer_start_y_mut(self)[i] = 0;
        lh_ui_scroll_view_get_pointer_last_position_mut(self)[i] = 0;
        lh_ui_scroll_view_get_pointer_ids_mut(self)[i] = 0;
        lh_ui_scroll_view_get_pointer_active_mut(self)[i] = lh_bool_false;
        lh_ui_scroll_view_get_pointer_dragging_mut(self)[i] = lh_bool_false;
    }
    lh_ui_linear_layout_change_alignment(lh_ui_scroll_view_get_layout_mut(self),
                                         LH_UI_LAYOUT_ALIGN_STRETCH);
    lh_ui_object_set_class(lh_ui_scroll_view_get_object_mut(self), &lh_ui_scroll_view_class);
}

lh_bool_t
lh_ui_scroll_view_should_intercept(const lh_ui_scroll_view_t *self, lh_u8_t pointer_id, lh_s16_t x,
                                   lh_s16_t y)
{
    lh_u8_t slot = lh_ui_scroll_view_get_pointer_slot(self, pointer_id);
    if (slot == LH_UI_SCENE_POINTER_CAPACITY)
    {
        return lh_bool_false;
    }
    lh_bool_t horizontal = (lh_bool_t)(lh_ui_scroll_view_get_direction(self) == LH_UI_LAYOUT_ROW);
    lh_s32_t position = horizontal ? x : y;
    lh_s32_t cross_position = horizontal ? y : x;
    lh_s32_t start_position = horizontal ? lh_ui_scroll_view_get_pointer_start_x(self)[slot]
                                         : lh_ui_scroll_view_get_pointer_start_y(self)[slot];
    lh_s32_t cross_start = horizontal ? lh_ui_scroll_view_get_pointer_start_y(self)[slot]
                                      : lh_ui_scroll_view_get_pointer_start_x(self)[slot];
    lh_s32_t delta = position - start_position;
    lh_s32_t cross_delta = cross_position - cross_start;
    lh_s32_t distance = delta < 0 ? -delta : delta;
    lh_s32_t cross_distance = cross_delta < 0 ? -cross_delta : cross_delta;
    lh_u16_t maximum = lh_ui_scroll_view_get_max_offset(self);
    lh_bool_t can_scroll = delta < 0 ? lh_ui_scroll_view_get_offset(self) < maximum
                                     : lh_ui_scroll_view_get_offset(self) > 0;

    return (lh_bool_t)(can_scroll && distance > 4 && distance >= cross_distance);
}

void
lh_ui_scroll_view_apply(lh_ui_scroll_view_t *self)
{
    lh_ui_object_t *object = lh_ui_scroll_view_get_object_mut(self);
    const lh_ui_object_t *child;
    const lh_ui_rect_t *bounds;
    lh_s32_t content_end = 0;
    lh_s32_t child_end;
    lh_bool_t horizontal = (lh_bool_t)(lh_ui_scroll_view_get_direction(self) == LH_UI_LAYOUT_ROW);
    lh_bool_t has_child = lh_bool_false;

    /* Layout keeps child positions in content coordinates; scrolling is a
       translation applied by the scene while composing descendants. */
    lh_ui_linear_layout_apply(lh_ui_scroll_view_get_layout_mut(self));
    for (child = lh_ui_object_get_first_child(object); child != lh_null;
         child = lh_ui_object_get_next_sibling(child))
    {
        if (lh_ui_object_is_collapsed(child))
        {
            continue;
        }
        bounds = lh_ui_object_get_bounds(child);
        child_end = horizontal ? (lh_s32_t)lh_ui_rect_get_x(bounds) + lh_ui_rect_get_width(bounds)
                               : (lh_s32_t)lh_ui_rect_get_y(bounds) + lh_ui_rect_get_height(bounds);
        if (!has_child || child_end > content_end)
        {
            content_end = child_end;
        }
        has_child = lh_bool_true;
    }
    lh_ui_scroll_view_set_content_extent(
        self, (lh_u16_t)(content_end > LH_U16_T_MAX ? LH_U16_T_MAX : content_end));

    {
        lh_u16_t maximum = lh_ui_scroll_view_get_max_offset(self);
        if (lh_ui_scroll_view_get_offset(self) > maximum)
        {
            lh_ui_scroll_view_set_scroll_offset(self, maximum);
        }
    }
    lh_ui_scroll_view_sync_children_offset(self);
}

void
lh_ui_scroll_view_change_content_extent(lh_ui_scroll_view_t *self, lh_u16_t extent)
{
    lh_u16_t maximum;
    lh_ui_scroll_view_set_content_extent(self, extent);
    maximum = lh_ui_scroll_view_get_max_offset(self);
    if (lh_ui_scroll_view_get_offset(self) > maximum)
    {
        lh_ui_scroll_view_set_scroll_offset(self, maximum);
    }
    lh_ui_scroll_view_sync_children_offset(self);
}

void
lh_ui_scroll_view_scroll_by(lh_ui_scroll_view_t *self, lh_s16_t delta)
{
    lh_s32_t offset = (lh_s32_t)lh_ui_scroll_view_get_offset(self) + delta;
    lh_u16_t maximum = lh_ui_scroll_view_get_max_offset(self);
    if (offset < 0)
    {
        offset = 0;
    }
    if (offset > maximum)
    {
        offset = maximum;
    }
    if (offset != lh_ui_scroll_view_get_offset(self))
    {
        lh_ui_scroll_view_set_scroll_offset(self, (lh_u16_t)offset);
        lh_ui_scroll_view_sync_children_offset(self);
    }
}

void
lh_ui_scroll_view_ensure_visible(lh_ui_scroll_view_t *self, const lh_ui_object_t *child)
{
    const lh_ui_rect_t *child_bounds = lh_ui_object_get_bounds(child);
    const lh_ui_object_t *current = child;
    const lh_ui_rect_t *view_bounds =
        lh_ui_object_get_bounds(lh_ui_scroll_view_get_object_const(self));
    lh_bool_t horizontal = (lh_bool_t)(lh_ui_scroll_view_get_direction(self) == LH_UI_LAYOUT_ROW);
    lh_s32_t leading =
        horizontal ? lh_ui_linear_layout_get_padding_left(lh_ui_scroll_view_get_layout_mut(self))
                   : lh_ui_linear_layout_get_padding_top(lh_ui_scroll_view_get_layout_mut(self));
    lh_s32_t trailing =
        (horizontal ? lh_ui_rect_get_width(view_bounds) : lh_ui_rect_get_height(view_bounds)) -
        (horizontal
             ? lh_ui_linear_layout_get_padding_right(lh_ui_scroll_view_get_layout_mut(self))
             : lh_ui_linear_layout_get_padding_bottom(lh_ui_scroll_view_get_layout_mut(self)));
    lh_s32_t child_x = 0;
    lh_s32_t child_y = 0;
    const lh_ui_object_t *parent;
    lh_s32_t child_leading;
    lh_s32_t child_trailing;
    lh_s32_t offset = lh_ui_scroll_view_get_offset(self);

    while (current != lh_ui_scroll_view_get_object_const(self))
    {
        if (current == lh_null)
        {
            return;
        }
        if (!lh_ui_object_is_visible(current))
        {
            return;
        }
        child_bounds = lh_ui_object_get_bounds(current);
        child_x += lh_ui_rect_get_x(child_bounds);
        child_y += lh_ui_rect_get_y(child_bounds);
        parent = lh_ui_object_get_parent(current);
        if (parent == lh_null)
        {
            return;
        }
        if (!lh_ui_object_is_visible(parent))
        {
            return;
        }
        if (parent != lh_ui_scroll_view_get_object_const(self))
        {
            child_x += lh_ui_object_get_children_offset_x(parent);
            child_y += lh_ui_object_get_children_offset_y(parent);
        }
        current = parent;
    }
    child_bounds = lh_ui_object_get_bounds(child);
    child_leading = horizontal ? child_x : child_y;
    child_trailing = child_leading + (horizontal ? lh_ui_rect_get_width(child_bounds)
                                                 : lh_ui_rect_get_height(child_bounds));
    child_leading -= lh_ui_scroll_view_get_offset(self);
    child_trailing -= lh_ui_scroll_view_get_offset(self);

    if (child_leading < leading)
    {
        offset += child_leading - leading;
    }
    else if (child_trailing > trailing)
    {
        offset += child_trailing - trailing;
    }
    if (offset < 0)
    {
        offset = 0;
    }
    offset = lh_math_min(offset, LH_S16_T_MAX);
    {
        lh_u16_t maximum = lh_ui_scroll_view_get_max_offset(self);
        if (offset > maximum)
        {
            offset = maximum;
        }
    }
    if (offset != lh_ui_scroll_view_get_offset(self))
    {
        lh_ui_scroll_view_set_scroll_offset(self, (lh_u16_t)offset);
        lh_ui_scroll_view_sync_children_offset(self);
    }
}

void
lh_ui_scroll_view_arrange_object(lh_ui_object_t *object)
{
    lh_ui_scroll_view_apply((lh_ui_scroll_view_t *)object);
}

void
lh_ui_scroll_view_focus_child(lh_ui_object_t *scope, lh_ui_object_t *focused)
{
    if (scope != focused)
    {
        lh_ui_scroll_view_ensure_visible((lh_ui_scroll_view_t *)scope, focused);
    }
}

void
lh_ui_scroll_view_apply_with_extent(lh_ui_scroll_view_t *self, lh_u16_t extent)
{
    lh_ui_linear_layout_apply(lh_ui_scroll_view_get_layout_mut(self));
    lh_ui_scroll_view_change_content_extent(self, extent);
}

void
lh_ui_scroll_view_set_direction(lh_ui_scroll_view_t *self, lh_ui_layout_direction_t direction)
{
    lh_ui_linear_layout_change_direction(lh_ui_scroll_view_get_layout_mut(self), direction);
    lh_ui_scroll_view_set_scroll_offset(self, 0);
    lh_ui_scroll_view_apply(self);
}

lh_bool_t
lh_ui_scroll_view_try_handle_pointer(lh_ui_scroll_view_t *self, lh_ui_scene_t *scene,
                                     lh_ui_object_t *target, lh_ui_pointer_action_t action,
                                     lh_u8_t pointer_id, lh_s16_t x, lh_s16_t y)
{
    lh_s32_t delta;
    lh_u8_t slot;
    (void)scene;
    (void)target;

    if (action == LH_UI_POINTER_WHEEL_UP)
    {
        lh_ui_scroll_view_scroll_by(self, -16);
        return lh_bool_true;
    }
    if (action == LH_UI_POINTER_WHEEL_DOWN)
    {
        lh_ui_scroll_view_scroll_by(self, 16);
        return lh_bool_true;
    }
    if (action == LH_UI_POINTER_DOWN)
    {
        slot = lh_ui_scroll_view_get_pointer_slot(self, pointer_id);
        if (slot == LH_UI_SCENE_POINTER_CAPACITY)
        {
            slot = lh_ui_scroll_view_find_free_pointer_slot(self);
        }
        if (slot == LH_UI_SCENE_POINTER_CAPACITY)
        {
            return lh_bool_false;
        }
        lh_ui_scroll_view_get_pointer_ids_mut(self)[slot] = pointer_id;
        lh_ui_scroll_view_get_pointer_start_x_mut(self)[slot] = x;
        lh_ui_scroll_view_get_pointer_start_y_mut(self)[slot] = y;
        lh_ui_scroll_view_get_pointer_last_position_mut(self)[slot] =
            lh_ui_scroll_view_get_direction(self) == LH_UI_LAYOUT_ROW ? x : y;
        lh_ui_scroll_view_get_pointer_active_mut(self)[slot] = lh_bool_true;
        lh_ui_scroll_view_get_pointer_dragging_mut(self)[slot] = lh_bool_false;
        return lh_bool_true;
    }
    slot = lh_ui_scroll_view_get_pointer_slot(self, pointer_id);
    if (slot == LH_UI_SCENE_POINTER_CAPACITY)
    {
        return lh_bool_false;
    }
    if (action == LH_UI_POINTER_MOVE)
    {
        lh_bool_t horizontal =
            (lh_bool_t)(lh_ui_scroll_view_get_direction(self) == LH_UI_LAYOUT_ROW);
        lh_s32_t position = horizontal ? x : y;
        lh_s32_t cross_position = horizontal ? y : x;
        lh_s32_t start_position = horizontal ? lh_ui_scroll_view_get_pointer_start_x(self)[slot]
                                             : lh_ui_scroll_view_get_pointer_start_y(self)[slot];
        lh_s32_t cross_start = horizontal ? lh_ui_scroll_view_get_pointer_start_y(self)[slot]
                                          : lh_ui_scroll_view_get_pointer_start_x(self)[slot];
        lh_s32_t cross_delta = cross_position - cross_start;
        lh_s32_t axis_distance;
        lh_s32_t cross_distance = cross_delta < 0 ? -cross_delta : cross_delta;

        delta = position - start_position;
        axis_distance = delta < 0 ? -delta : delta;
        if (!lh_ui_scroll_view_get_pointer_dragging(self)[slot] && axis_distance > 4 &&
            axis_distance >= cross_distance)
        {
            lh_ui_scroll_view_get_pointer_dragging_mut(self)[slot] = lh_bool_true;
        }
        if (lh_ui_scroll_view_get_pointer_dragging(self)[slot])
        {
            delta = (lh_s32_t)lh_ui_scroll_view_get_pointer_last_position(self)[slot] - position;
            delta = lh_math_clamp(delta, LH_S16_T_MIN, LH_S16_T_MAX);
            lh_ui_scroll_view_scroll_by(self, (lh_s16_t)delta);
            lh_ui_scroll_view_get_pointer_last_position_mut(self)[slot] = position;
        }
        return lh_bool_true;
    }
    if (action == LH_UI_POINTER_UP || action == LH_UI_POINTER_CANCEL)
    {
        lh_ui_scroll_view_get_pointer_active_mut(self)[slot] = lh_bool_false;
        lh_ui_scroll_view_get_pointer_dragging_mut(self)[slot] = lh_bool_false;
        return lh_bool_true;
    }
    return lh_bool_false;
}

lh_bool_t
lh_ui_scroll_view_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                          lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
{
    return lh_ui_scroll_view_try_handle_pointer((lh_ui_scroll_view_t *)object, scene, target,
                                                action, pointer_id, x, y);
}

lh_bool_t
lh_ui_scroll_view_pointer_intercept(lh_ui_scene_t *scene, lh_ui_object_t *object,
                                    lh_ui_object_t *target, lh_u8_t pointer_id,
                                    lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
{
    lh_ui_scroll_view_t *self = (lh_ui_scroll_view_t *)object;
    if (action == LH_UI_POINTER_DOWN)
    {
        lh_ui_scroll_view_try_handle_pointer(self, scene, target, action, pointer_id, x, y);
        return lh_bool_false;
    }
    if (action == LH_UI_POINTER_MOVE && lh_ui_scroll_view_should_intercept(self, pointer_id, x, y))
    {
        lh_ui_scroll_view_try_handle_pointer(self, scene, target, action, pointer_id, x, y);
        return lh_bool_true;
    }
    if (action == LH_UI_POINTER_UP || action == LH_UI_POINTER_CANCEL)
    {
        lh_ui_scroll_view_try_handle_pointer(self, scene, target, action, pointer_id, x, y);
    }
    return lh_bool_false;
}
