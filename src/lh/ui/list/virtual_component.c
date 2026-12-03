/** @file virtual_component.c @brief Optional virtualized list component. */
#include <lh/ui/list.h>
#include "internal.h"

lh_u8_t
lh_ui_list_get_virtual_slot(const lh_ui_list_t *self, const lh_ui_object_t *row)
{
    if (lh_ui_list_get_virtual_source(self) == lh_null)
    {
        return 0;
    }
    for (lh_u8_t slot = 0;
         slot < lh_ui_list_virtual_get_row_capacity(lh_ui_list_get_virtual_source(self)); ++slot)
    {
        if (lh_ui_list_virtual_get_rows(lh_ui_list_get_virtual_source(self))[slot] == row)
        {
            return slot;
        }
    }
    return lh_ui_list_virtual_get_row_capacity(lh_ui_list_get_virtual_source(self));
}

lh_ui_object_t *
lh_ui_list_virtual_find_row(const lh_ui_list_t *self, lh_u16_t item_index)
{
    for (lh_u8_t slot = 0;
         slot < lh_ui_list_virtual_get_row_capacity(lh_ui_list_get_virtual_source(self)); ++slot)
    {
        if (lh_ui_list_virtual_get_indices(lh_ui_list_get_virtual_source(self))[slot] == item_index)
        {
            return lh_ui_list_virtual_get_rows(lh_ui_list_get_virtual_source(self))[slot];
        }
    }
    return lh_null;
}

lh_u16_t
lh_ui_list_get_virtual_extent(const lh_ui_list_t *self, lh_u16_t padding_top)
{
    if (lh_ui_list_virtual_get_item_count(lh_ui_list_get_virtual_source(self)) == 0)
    {
        return 0;
    }
    lh_u32_t room = LH_U16_T_MAX - padding_top;
    lh_u16_t gap = lh_ui_scroll_view_get_gap(lh_ui_list_get_view(self));
    lh_u32_t gaps =
        (lh_u32_t)(lh_ui_list_virtual_get_item_count(lh_ui_list_get_virtual_source(self)) - 1u) *
        gap;
    if (gaps > room)
    {
        return LH_U16_T_MAX;
    }
    room -= gaps;
    if (lh_ui_list_virtual_get_row_height(lh_ui_list_get_virtual_source(self)) >
        room / lh_ui_list_virtual_get_item_count(lh_ui_list_get_virtual_source(self)))
    {
        return LH_U16_T_MAX;
    }
    return (
        lh_u16_t)(padding_top + gaps +
                  (lh_u32_t)lh_ui_list_virtual_get_item_count(lh_ui_list_get_virtual_source(self)) *
                      lh_ui_list_virtual_get_row_height(lh_ui_list_get_virtual_source(self)));
}

lh_bool_t
lh_ui_list_virtual_row_is_pinned(const lh_ui_list_t *self, const lh_ui_object_t *row)
{
    if (row == lh_ui_list_virtual_get_focused_row(lh_ui_list_get_virtual_source(self)) &&
        lh_ui_list_virtual_get_selected_index(lh_ui_list_get_virtual_source(self)) <
            lh_ui_list_virtual_get_item_count(lh_ui_list_get_virtual_source(self)))
    {
        return lh_bool_true;
    }
    for (lh_u8_t pointer_slot = 0; pointer_slot < LH_UI_SCENE_POINTER_CAPACITY; ++pointer_slot)
    {
        if (lh_ui_list_is_pointer_active(self, pointer_slot) &&
            lh_ui_list_get_pointer_row(self, pointer_slot) == row &&
            lh_ui_list_virtual_get_pointer_item_index(lh_ui_list_get_virtual_source(self),
                                                      pointer_slot) <
                lh_ui_list_virtual_get_item_count(lh_ui_list_get_virtual_source(self)))
        {
            return lh_bool_true;
        }
    }
    return lh_bool_false;
}

lh_u16_t
lh_ui_list_get_virtual_pinned_index(const lh_ui_list_t *self, const lh_ui_object_t *row)
{
    if (row == lh_ui_list_virtual_get_focused_row(lh_ui_list_get_virtual_source(self)) &&
        lh_ui_list_virtual_get_selected_index(lh_ui_list_get_virtual_source(self)) <
            lh_ui_list_virtual_get_item_count(lh_ui_list_get_virtual_source(self)))
    {
        return lh_ui_list_virtual_get_selected_index(lh_ui_list_get_virtual_source(self));
    }
    for (lh_u8_t pointer_slot = 0; pointer_slot < LH_UI_SCENE_POINTER_CAPACITY; ++pointer_slot)
    {
        if (lh_ui_list_is_pointer_active(self, pointer_slot) &&
            lh_ui_list_get_pointer_row(self, pointer_slot) == row &&
            lh_ui_list_virtual_get_pointer_item_index(lh_ui_list_get_virtual_source(self),
                                                      pointer_slot) <
                lh_ui_list_virtual_get_item_count(lh_ui_list_get_virtual_source(self)))
        {
            return lh_ui_list_virtual_get_pointer_item_index(lh_ui_list_get_virtual_source(self),
                                                             pointer_slot);
        }
    }
    return LH_UI_LIST_NO_ITEM;
}

lh_bool_t
lh_ui_list_virtual_item_is_pinned(const lh_ui_list_t *self, lh_u16_t item_index)
{
    if (lh_ui_list_virtual_get_selected_index(lh_ui_list_get_virtual_source(self)) == item_index &&
        lh_ui_list_virtual_get_focused_row(lh_ui_list_get_virtual_source(self)) != lh_null)
    {
        return lh_bool_true;
    }
    for (lh_u8_t pointer_slot = 0; pointer_slot < LH_UI_SCENE_POINTER_CAPACITY; ++pointer_slot)
    {
        if (lh_ui_list_is_pointer_active(self, pointer_slot) &&
            lh_ui_list_virtual_get_pointer_item_index(lh_ui_list_get_virtual_source(self),
                                                      pointer_slot) == item_index)
        {
            return lh_bool_true;
        }
    }
    return lh_bool_false;
}

lh_bool_t
lh_ui_list_virtual_assign(lh_ui_list_t *self, lh_u8_t slot, lh_u16_t item_index,
                          lh_u16_t padding_top, lh_u32_t stride)
{
    const lh_math_rect_t *old_bounds;

    if (item_index >= lh_ui_list_virtual_get_item_count(lh_ui_list_get_virtual_source(self)) ||
        padding_top > LH_S16_T_MAX ||
        item_index > (lh_u16_t)((LH_S16_T_MAX - padding_top) / stride))
    {
        lh_ui_list_virtual_get_indices_mut(lh_ui_list_get_virtual_source_mut(self))[slot] =
            LH_UI_LIST_NO_ITEM;
        lh_ui_object_set_visible(
            lh_ui_list_virtual_get_rows(lh_ui_list_get_virtual_source(self))[slot], lh_bool_false);
        return lh_bool_false;
    }
    if (lh_ui_list_virtual_get_indices_mut(lh_ui_list_get_virtual_source_mut(self))[slot] !=
        item_index)
    {
        lh_ui_object_set_visible(
            lh_ui_list_virtual_get_rows(lh_ui_list_get_virtual_source(self))[slot], lh_bool_true);
        lh_ui_list_virtual_get_bind(lh_ui_list_get_virtual_source(self))(
            lh_ui_list_virtual_get_rows(lh_ui_list_get_virtual_source(self))[slot], item_index,
            lh_ui_list_virtual_get_context_mut(lh_ui_list_get_virtual_source_mut(self)));
        lh_ui_list_virtual_get_indices_mut(lh_ui_list_get_virtual_source_mut(self))[slot] =
            item_index;
    }
    else
    {
        lh_ui_object_set_visible(
            lh_ui_list_virtual_get_rows(lh_ui_list_get_virtual_source(self))[slot], lh_bool_true);
    }

    old_bounds = lh_ui_object_get_bounds(
        lh_ui_list_virtual_get_rows(lh_ui_list_get_virtual_source(self))[slot]);
    lh_u16_t width = lh_math_rect_get_width(old_bounds);
    lh_u16_t height = lh_math_rect_get_height(old_bounds);
    lh_u16_t y = (lh_u16_t)(padding_top + item_index * stride);
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, lh_math_rect_get_x(old_bounds), (lh_s16_t)y, width,
                   lh_ui_list_virtual_get_row_height(lh_ui_list_get_virtual_source(self)) != 0
                       ? lh_ui_list_virtual_get_row_height(lh_ui_list_get_virtual_source(self))
                       : height);
    lh_ui_object_set_layout_bounds(
        lh_ui_list_virtual_get_rows(lh_ui_list_get_virtual_source(self))[slot], &bounds);
    return lh_bool_true;
}

void
lh_ui_list_clear_virtual_source(lh_ui_list_t *self)
{
    lh_ui_list_virtual_t *source = lh_ui_list_get_virtual_source_mut(self);

    if (source == lh_null)
    {
        return;
    }
    lh_ui_list_set_virtual_source(self, lh_null);
    lh_ui_list_set_default_class(self);
    for (lh_u8_t slot = 0; slot < lh_ui_list_virtual_get_row_capacity(source); ++slot)
    {
        lh_ui_list_virtual_get_indices_mut(source)[slot] = LH_UI_LIST_NO_ITEM;
        lh_ui_object_set_visible(lh_ui_list_virtual_get_rows(source)[slot], lh_bool_true);
    }
    lh_ui_list_virtual_set_indices(source, lh_null);
    lh_ui_list_virtual_set_rows(source, lh_null);
    lh_ui_list_virtual_set_focused_row(source, lh_null);
    lh_ui_list_virtual_set_bind(source, lh_null);
    lh_ui_list_virtual_set_context(source, lh_null);
    lh_ui_list_virtual_set_item_count(source, 0);
    lh_ui_list_virtual_set_row_height(source, 0);
    lh_ui_list_virtual_set_selected_index(source, LH_UI_LIST_NO_ITEM);
    lh_ui_list_virtual_set_row_capacity(source, 0);
    for (lh_u8_t slot = 0; slot < LH_UI_SCENE_POINTER_CAPACITY; ++slot)
    {
        lh_ui_list_virtual_set_pointer_item_index(source, slot, LH_UI_LIST_NO_ITEM);
    }
    lh_ui_object_invalidate_layout(lh_ui_list_get_object_mut(self));
    lh_ui_scroll_view_apply(lh_ui_list_get_view_mut(self));
}

lh_u16_t
lh_ui_list_get_item_count(const lh_ui_list_t *self)
{
    return lh_ui_list_get_virtual_source(self) != lh_null
               ? lh_ui_list_virtual_get_item_count(lh_ui_list_get_virtual_source(self))
               : 0;
}

void
lh_ui_list_arrange_virtual(lh_ui_list_t *self)
{
    lh_u16_t padding_top;

    lh_u16_t unused_right;
    lh_u16_t unused_bottom;
    lh_u16_t unused_left;

    lh_ui_scroll_view_get_insets(lh_ui_list_get_view_mut(self), &padding_top, &unused_right,
                                 &unused_bottom, &unused_left);
    lh_u16_t extent = lh_ui_list_get_virtual_extent(self, padding_top);
    lh_ui_scroll_view_change_content_extent(lh_ui_list_get_view_mut(self), extent);
    lh_u16_t offset = lh_ui_scroll_view_get_offset(lh_ui_list_get_view_mut(self));
    lh_u32_t stride =
        (lh_u32_t)lh_ui_list_virtual_get_row_height(lh_ui_list_get_virtual_source(self)) +
        lh_ui_scroll_view_get_gap(lh_ui_list_get_view_mut(self));
    lh_u16_t first_index = offset <= padding_top ? 0 : (lh_u16_t)((offset - padding_top) / stride);
    lh_u32_t visible_end = (lh_u32_t)first_index +
                           lh_ui_list_virtual_get_row_capacity(lh_ui_list_get_virtual_source(self));
    lh_u16_t candidate = first_index;
    lh_u16_t item_index;
    for (lh_u8_t slot = 0;
         slot < lh_ui_list_virtual_get_row_capacity(lh_ui_list_get_virtual_source(self)); ++slot)
    {
        lh_ui_object_t *row =
            lh_ui_list_virtual_get_rows(lh_ui_list_get_virtual_source(self))[slot];
        if (lh_ui_list_virtual_row_is_pinned(self, row))
        {
            lh_ui_list_virtual_assign(self, slot, lh_ui_list_get_virtual_pinned_index(self, row),
                                      padding_top, stride);
            continue;
        }
        while (candidate < visible_end && lh_ui_list_virtual_item_is_pinned(self, candidate))
        {
            ++candidate;
        }
        if ((lh_u32_t)candidate >= visible_end || candidate < first_index)
        {
            lh_ui_list_virtual_get_indices_mut(lh_ui_list_get_virtual_source_mut(self))[slot] =
                LH_UI_LIST_NO_ITEM;
            lh_ui_object_set_visible(
                lh_ui_list_virtual_get_rows(lh_ui_list_get_virtual_source(self))[slot],
                lh_bool_false);
            continue;
        }
        item_index = candidate++;
        if (item_index < first_index ||
            !lh_ui_list_virtual_assign(self, slot, item_index, padding_top, stride))
        {
            continue;
        }
    }
}

lh_u16_t
lh_ui_list_get_item_index(const lh_ui_list_t *self, const lh_ui_object_t *row)
{
    if (lh_ui_list_get_virtual_source(self) == lh_null)
    {
        return LH_UI_LIST_NO_ITEM;
    }
    lh_u8_t slot = lh_ui_list_get_virtual_slot(self, row);
    return slot < lh_ui_list_virtual_get_row_capacity(lh_ui_list_get_virtual_source(self))
               ? lh_ui_list_virtual_get_indices(lh_ui_list_get_virtual_source(self))[slot]
               : LH_UI_LIST_NO_ITEM;
}

lh_ui_object_t *
lh_ui_list_virtual_reveal(lh_ui_list_t *self, lh_u16_t item_index)
{
    lh_u32_t stride =
        (lh_u32_t)lh_ui_list_virtual_get_row_height(lh_ui_list_get_virtual_source(self)) +
        lh_ui_scroll_view_get_gap(lh_ui_list_get_view_mut(self));
    const lh_math_rect_t *view_bounds =
        lh_ui_object_get_bounds(lh_ui_scroll_view_get_object_const(lh_ui_list_get_view(self)));

    if (item_index >= lh_ui_list_virtual_get_item_count(lh_ui_list_get_virtual_source(self)) ||
        stride == 0)
    {
        return lh_null;
    }
    lh_u16_t top;
    lh_u16_t unused_right;
    lh_u16_t bottom;
    lh_u16_t unused_left;

    lh_ui_scroll_view_get_insets(lh_ui_list_get_view_mut(self), &top, &unused_right, &bottom,
                                 &unused_left);
    if (top > LH_S16_T_MAX || item_index > (lh_u16_t)((LH_S16_T_MAX - top) / stride))
    {
        return lh_null;
    }
    lh_s32_t row_top = (lh_s32_t)top + (lh_s32_t)item_index * (lh_s32_t)stride;
    lh_u16_t offset = lh_ui_scroll_view_get_offset(lh_ui_list_get_view(self));
    lh_s32_t leading = (lh_s32_t)offset + top;
    lh_s32_t trailing = (lh_s32_t)offset + lh_math_rect_get_height(view_bounds) - bottom;
    lh_s32_t target = offset;
    if (row_top < leading)
    {
        target = row_top - top;
    }
    else if (row_top + lh_ui_list_virtual_get_row_height(lh_ui_list_get_virtual_source(self)) >
             trailing)
    {
        target = row_top + lh_ui_list_virtual_get_row_height(lh_ui_list_get_virtual_source(self)) -
                 lh_math_rect_get_height(view_bounds) + bottom;
    }
    if (target < 0)
    {
        target = 0;
    }
    if (target > lh_ui_scroll_view_get_max_offset(lh_ui_list_get_view_mut(self)))
    {
        target = lh_ui_scroll_view_get_max_offset(lh_ui_list_get_view_mut(self));
    }
    lh_s32_t delta = target - offset;
    lh_ui_scroll_view_scroll_by(lh_ui_list_get_view_mut(self), (lh_s16_t)delta);
    lh_ui_list_arrange_virtual(self);
    return lh_ui_list_virtual_find_row(self, item_index);
}

void
lh_ui_list_focus_child(lh_ui_object_t *scope, lh_ui_object_t *focused)
{
    lh_ui_list_t *self = (lh_ui_list_t *)scope;
    lh_ui_object_t *row;
    if (lh_ui_list_get_virtual_source(self) == lh_null)
    {
        lh_ui_scroll_view_focus_child(scope, focused);
        return;
    }
    row = lh_ui_list_get_row(self, focused);
    lh_u16_t index = lh_ui_list_get_item_index(self, row);
    if (row == lh_null || index == LH_UI_LIST_NO_ITEM)
    {
        return;
    }
    lh_ui_list_virtual_set_focused_row(lh_ui_list_get_virtual_source_mut(self), row);
    lh_ui_list_virtual_set_selected_index(lh_ui_list_get_virtual_source_mut(self), index);
    lh_ui_list_arrange_virtual(self);
}

void
lh_ui_list_arrange(lh_ui_object_t *object)
{
    lh_ui_list_t *self = (lh_ui_list_t *)object;
    if (lh_ui_list_get_virtual_source(self) != lh_null)
    {
        lh_ui_list_arrange_virtual(self);
    }
    else
    {
        lh_ui_scroll_view_apply(lh_ui_list_get_view_mut(self));
    }
}

static const lh_ui_object_class_t lh_ui_list_virtual_class = {lh_null,
                                                              lh_ui_list_arrange,
                                                              lh_null,
                                                              lh_ui_list_move_focus,
                                                              lh_ui_list_pointer,
                                                              lh_null,
                                                              lh_ui_list_focus_child,
                                                              lh_null,
                                                              lh_null,
                                                              lh_null};

lh_bool_t
lh_ui_list_try_set_virtual_source(lh_ui_list_t *self, lh_ui_list_virtual_t *source,
                                  lh_ui_object_t *const *rows, lh_u16_t *indices,
                                  lh_u8_t row_capacity, lh_u16_t item_count, lh_u16_t row_height,
                                  lh_ui_list_bind_cb bind, void *context)
{
    const lh_ui_object_t *child;
    const lh_math_rect_t *bounds;
    lh_u16_t child_count = 0;

    if (source == lh_null || rows == lh_null || indices == lh_null || row_capacity == 0 ||
        row_height == 0 || bind == lh_null)
    {
        return lh_bool_false;
    }
    lh_u32_t stride =
        (lh_u32_t)row_height + lh_ui_scroll_view_get_gap(lh_ui_list_get_view_mut(self));
    if (stride == 0 || stride > lh_cast_static(lh_u32_t, LH_S16_T_MAX))
    {
        return lh_bool_false;
    }
    bounds = lh_ui_object_get_bounds(lh_ui_list_get_object_const(self));
    lh_u32_t required_rows = (lh_u32_t)((lh_math_rect_get_height(bounds) + stride - 1u) / stride +
                                        LH_UI_SCENE_POINTER_CAPACITY + 2u);
    if (row_capacity < required_rows)
    {
        return lh_bool_false;
    }

    for (child = lh_ui_object_get_first_child(lh_ui_list_get_object_const(self)); child != lh_null;
         child = lh_ui_object_get_next_sibling(child))
    {
        if (++child_count > row_capacity)
        {
            return lh_bool_false;
        }
    }
    if (child_count != row_capacity)
    {
        return lh_bool_false;
    }
    for (lh_u8_t slot = 0; slot < row_capacity; ++slot)
    {
        const lh_ui_layout_constraints_t *constraints;
        if (rows[slot] == lh_null ||
            lh_ui_object_get_parent(rows[slot]) != lh_ui_list_get_object_const(self) ||
            !lh_ui_list_is_row(rows[slot]))
        {
            return lh_bool_false;
        }
        constraints = lh_ui_object_get_layout_constraints(rows[slot]);
        if (constraints != lh_null &&
            (lh_ui_layout_constraints_get_minimum_height(constraints) > row_height ||
             lh_ui_layout_constraints_get_maximum_height(constraints) < row_height))
        {
            return lh_bool_false;
        }
        for (lh_u8_t other = 0; other < slot; ++other)
        {
            if (rows[other] == rows[slot])
            {
                return lh_bool_false;
            }
        }
    }

    lh_ui_list_set_virtual_source(self, source);
    lh_ui_list_virtual_set_rows(source, rows);
    lh_ui_list_virtual_set_indices(source, indices);
    lh_ui_list_virtual_set_focused_row(source, lh_null);
    lh_ui_list_virtual_set_bind(source, bind);
    lh_ui_list_virtual_set_context(source, context);
    lh_ui_list_virtual_set_item_count(source, item_count);
    lh_ui_list_virtual_set_row_height(source, row_height);
    lh_ui_list_virtual_set_selected_index(source, LH_UI_LIST_NO_ITEM);
    lh_ui_list_virtual_set_row_capacity(source, row_capacity);
    for (lh_u8_t slot = 0; slot < LH_UI_SCENE_POINTER_CAPACITY; ++slot)
    {
        lh_ui_list_virtual_set_pointer_item_index(source, slot, LH_UI_LIST_NO_ITEM);
    }
    for (lh_u8_t slot = 0; slot < row_capacity; ++slot)
    {
        lh_ui_list_virtual_get_indices_mut(lh_ui_list_get_virtual_source_mut(self))[slot] =
            LH_UI_LIST_NO_ITEM;
    }
    lh_ui_list_set_object_class(self, &lh_ui_list_virtual_class);
    lh_ui_object_invalidate_layout(lh_ui_list_get_object_mut(self));
    lh_ui_list_arrange_virtual(self);
    return lh_bool_true;
}

void
lh_ui_list_refresh_items(lh_ui_list_t *self)
{
    if (lh_ui_list_get_virtual_source(self) == lh_null)
    {
        return;
    }
    for (lh_u8_t slot = 0;
         slot < lh_ui_list_virtual_get_row_capacity(lh_ui_list_get_virtual_source(self)); ++slot)
    {
        lh_ui_list_virtual_get_indices_mut(lh_ui_list_get_virtual_source_mut(self))[slot] =
            LH_UI_LIST_NO_ITEM;
    }
    lh_ui_list_arrange_virtual(self);
}

void
lh_ui_list_scroll_by(lh_ui_list_t *self, lh_s16_t delta)
{
    lh_ui_scroll_view_scroll_by(lh_ui_list_get_view_mut(self), delta);
    if (lh_ui_list_get_virtual_source(self) != lh_null)
    {
        lh_ui_list_arrange_virtual(self);
    }
}

lh_bool_t
lh_ui_list_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                   lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
{
    lh_ui_list_t *self = (lh_ui_list_t *)object;
    lh_ui_object_t *row;
    lh_bool_t refresh_virtual = lh_bool_false;

    lh_u8_t slot;
    if (action == LH_UI_POINTER_DOWN)
    {
        slot = lh_ui_list_get_pointer_slot(self, pointer_id);
        if (slot == LH_UI_SCENE_POINTER_CAPACITY)
        {
            slot = lh_ui_list_find_free_pointer_slot(self);
        }
        if (slot == LH_UI_SCENE_POINTER_CAPACITY)
        {
            return lh_bool_false;
        }
        lh_ui_list_set_pointer_id(self, slot, pointer_id);
        lh_ui_list_set_pointer_active(self, slot, lh_bool_true);
        row = lh_ui_list_get_row(self, target);
        lh_ui_list_set_pointer_row(self, slot,
                                   row != lh_null && lh_ui_list_is_row(row) ? row : lh_null);
        if (lh_ui_list_get_virtual_source(self) != lh_null)
        {
            lh_ui_list_virtual_set_pointer_item_index(
                lh_ui_list_get_virtual_source_mut(self), slot,
                lh_ui_list_get_pointer_row_mut(self, slot) != lh_null
                    ? lh_ui_list_get_item_index(self, lh_ui_list_get_pointer_row_mut(self, slot))
                    : LH_UI_LIST_NO_ITEM);
        }
        return lh_ui_scroll_view_try_handle_pointer(lh_ui_list_get_view_mut(self), scene, target,
                                                    action, pointer_id, x, y);
    }
    slot = lh_ui_list_get_pointer_slot(self, pointer_id);
    if (action == LH_UI_POINTER_UP)
    {
        row = lh_ui_list_get_row(self, target);
        if (slot != LH_UI_SCENE_POINTER_CAPACITY &&
            !lh_ui_scroll_view_is_dragging(lh_ui_list_get_view_mut(self), pointer_id) &&
            row == lh_ui_list_get_pointer_row_mut(self, slot) && row != lh_null)
        {
            if (lh_ui_list_get_virtual_source(self) != lh_null)
            {
                lh_u16_t item_index = lh_ui_list_get_item_index(self, row);
                row = item_index == LH_UI_LIST_NO_ITEM ||
                              item_index != lh_ui_list_virtual_get_pointer_item_index(
                                                lh_ui_list_get_virtual_source(self), slot)
                          ? lh_null
                          : lh_ui_list_virtual_reveal(self, item_index);
                if (row != lh_null)
                {
                    lh_ui_list_virtual_set_focused_row(lh_ui_list_get_virtual_source_mut(self),
                                                       row);
                    lh_ui_list_virtual_set_selected_index(lh_ui_list_get_virtual_source_mut(self),
                                                          item_index);
                    lh_ui_scene_try_set_focus(scene, row);
                }
            }
            if (row != lh_null)
            {
                lh_ui_list_activate_row(row);
            }
        }
        if (slot != LH_UI_SCENE_POINTER_CAPACITY)
        {
            lh_ui_list_set_pointer_row(self, slot, lh_null);
            lh_ui_list_set_pointer_active(self, slot, lh_bool_false);
            if (lh_ui_list_get_virtual_source(self) != lh_null)
            {
                lh_ui_list_virtual_set_pointer_item_index(lh_ui_list_get_virtual_source_mut(self),
                                                          slot, LH_UI_LIST_NO_ITEM);
            }
            refresh_virtual = lh_bool_true;
        }
    }
    if (action == LH_UI_POINTER_CANCEL && slot != LH_UI_SCENE_POINTER_CAPACITY)
    {
        lh_ui_list_set_pointer_row(self, slot, lh_null);
        lh_ui_list_set_pointer_active(self, slot, lh_bool_false);
        if (lh_ui_list_get_virtual_source(self) != lh_null)
        {
            lh_ui_list_virtual_set_pointer_item_index(lh_ui_list_get_virtual_source_mut(self), slot,
                                                      LH_UI_LIST_NO_ITEM);
        }
        refresh_virtual = lh_bool_true;
    }
    lh_u16_t previous_offset = lh_ui_scroll_view_get_offset(lh_ui_list_get_view_mut(self));
    {
        lh_bool_t handled = lh_ui_scroll_view_try_handle_pointer(
            lh_ui_list_get_view_mut(self), scene, target, action, pointer_id, x, y);
        if (lh_ui_list_get_virtual_source(self) != lh_null &&
            (refresh_virtual ||
             previous_offset != lh_ui_scroll_view_get_offset(lh_ui_list_get_view_mut(self))))
        {
            lh_ui_list_arrange_virtual(self);
        }
        return handled;
    }
}

lh_ui_object_t *
lh_ui_list_move_focus(lh_ui_object_t *scope, const lh_ui_object_t *focused, lh_u8_t direction)
{
    const lh_ui_object_t *row;
    const lh_ui_object_t *first = lh_null;
    const lh_ui_object_t *last = lh_null;
    const lh_ui_object_t *previous = lh_null;
    const lh_ui_object_t *next = lh_null;
    lh_bool_t found = lh_bool_false;
    lh_ui_list_t *self = (lh_ui_list_t *)scope;
    lh_ui_object_t *selected;
    lh_bool_t forward =
        (lh_bool_t)(direction == LH_UI_INPUT_DOWN || direction == LH_UI_INPUT_RIGHT);

    if (lh_ui_list_get_virtual_source(self) != lh_null)
    {
        lh_ui_object_t *focused_row = lh_ui_list_get_row(self, focused);
        lh_u16_t index = lh_ui_list_get_item_index(self, focused_row);
        lh_u16_t candidate;
        lh_u16_t maximum_index;
        lh_u16_t padding_top;
        lh_u32_t stride =
            (lh_u32_t)lh_ui_list_virtual_get_row_height(lh_ui_list_get_virtual_source(self)) +
            lh_ui_scroll_view_get_gap(lh_ui_list_get_view_mut(self));
        lh_u32_t reachable_count;
        lh_u16_t attempts;
        if (lh_ui_list_virtual_get_item_count(lh_ui_list_get_virtual_source(self)) == 0)
        {
            return lh_null;
        }
        lh_u16_t unused_right;
        lh_u16_t unused_bottom;
        lh_u16_t unused_left;

        lh_ui_scroll_view_get_insets(lh_ui_list_get_view_mut(self), &padding_top, &unused_right,
                                     &unused_bottom, &unused_left);
        if (padding_top > LH_S16_T_MAX)
        {
            return lh_null;
        }
        reachable_count = (LH_S16_T_MAX - padding_top) / stride + 1u;
        maximum_index =
            reachable_count > lh_ui_list_virtual_get_item_count(lh_ui_list_get_virtual_source(self))
                ? (lh_u16_t)(lh_ui_list_virtual_get_item_count(
                                 lh_ui_list_get_virtual_source(self)) -
                             1u)
                : (lh_u16_t)(reachable_count - 1u);
        if (index == LH_UI_LIST_NO_ITEM)
        {
            index = forward ? (lh_u16_t)(lh_ui_list_virtual_get_item_count(
                                             lh_ui_list_get_virtual_source(self)) -
                                         1u)
                            : 0;
        }
        if (index > maximum_index)
        {
            index = maximum_index;
        }
        for (attempts = 0; attempts <= maximum_index; ++attempts)
        {
            if (forward)
            {
                candidate = (lh_u16_t)(index >= maximum_index ? 0 : index + 1u);
            }
            else
            {
                candidate = index == 0 ? maximum_index : (lh_u16_t)(index - 1u);
            }
            selected = lh_ui_list_virtual_reveal(self, candidate);
            if (selected != lh_null && lh_ui_list_is_row(selected))
            {
                lh_ui_list_virtual_set_focused_row(lh_ui_list_get_virtual_source_mut(self),
                                                   selected);
                lh_ui_list_virtual_set_selected_index(lh_ui_list_get_virtual_source_mut(self),
                                                      candidate);
                return selected;
            }
            index = candidate;
        }
        return lh_null;
    }

    for (row = lh_ui_object_get_first_child(scope); row != lh_null;
         row = lh_ui_object_get_next_sibling(row))
    {
        if (!lh_ui_list_is_row(row))
        {
            continue;
        }
        if (first == lh_null)
        {
            first = row;
        }
        if (!found && !forward)
        {
            previous = row;
        }
        if (found && forward && next == lh_null)
        {
            next = row;
        }
        last = row;
        if (row == focused)
        {
            found = lh_bool_true;
        }
    }
    if (!found)
    {
        selected = (lh_ui_object_t *)(forward ? first : last);
    }
    else if (forward)
    {
        selected = (lh_ui_object_t *)(next != lh_null ? next : first);
    }
    else
    {
        selected = (lh_ui_object_t *)(previous != lh_null ? previous : last);
    }
    if (selected != lh_null)
    {
        lh_ui_scroll_view_ensure_visible(lh_ui_list_get_view_mut(self), selected);
    }
    return selected;
}

void
lh_ui_list_set_item_count(lh_ui_list_t *self, lh_u16_t item_count)
{
    if (lh_ui_list_get_virtual_source(self) == lh_null ||
        lh_ui_list_virtual_get_item_count(lh_ui_list_get_virtual_source(self)) == item_count)
    {
        return;
    }
    lh_ui_list_virtual_set_item_count(lh_ui_list_get_virtual_source_mut(self), item_count);
    lh_ui_object_invalidate_layout(lh_ui_list_get_object_mut(self));
    if (lh_ui_list_virtual_get_selected_index(lh_ui_list_get_virtual_source(self)) >= item_count)
    {
        if (item_count != 0 &&
            lh_ui_list_virtual_get_focused_row(lh_ui_list_get_virtual_source(self)) != lh_null)
        {
            lh_ui_list_virtual_set_selected_index(lh_ui_list_get_virtual_source_mut(self),
                                                  (lh_u16_t)(item_count - 1u));
        }
        else
        {
            lh_ui_list_virtual_set_selected_index(lh_ui_list_get_virtual_source_mut(self),
                                                  LH_UI_LIST_NO_ITEM);
            lh_ui_list_virtual_set_focused_row(lh_ui_list_get_virtual_source_mut(self), lh_null);
        }
    }
    lh_ui_list_refresh_items(self);
}

lh_bool_t
lh_ui_list_try_set_selected_index(lh_ui_list_t *self, lh_ui_scene_t *scene, lh_u16_t item_index)
{
    lh_ui_object_t *row;
    if (lh_ui_list_get_virtual_source(self) == lh_null ||
        item_index >= lh_ui_list_virtual_get_item_count(lh_ui_list_get_virtual_source(self)))
    {
        return lh_bool_false;
    }
    row = lh_ui_list_virtual_reveal(self, item_index);
    return row != lh_null && lh_ui_scene_try_set_focus(scene, row);
}
