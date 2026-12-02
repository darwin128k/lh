/** @file list.c @brief Vertical selectable list container. */
#include <lh/ui/list.h>
#include "list/internal.h"

const lh_ui_scroll_view_t *
lh_ui_list_get_view(const lh_ui_list_t *self)
{
    return &self->view;
}

lh_ui_scroll_view_t *
lh_ui_list_get_view_mut(lh_ui_list_t *self)
{
    return &self->view;
}

void
lh_ui_list_set_view(lh_ui_list_t *self, const lh_ui_scroll_view_t *view)
{
    self->view = *view;
}

const lh_ui_object_t *
lh_ui_list_get_pointer_row(const lh_ui_list_t *self, lh_u8_t slot)
{
    return self->pointer_rows[slot];
}

lh_ui_object_t *
lh_ui_list_get_pointer_row_mut(lh_ui_list_t *self, lh_u8_t slot)
{
    return self->pointer_rows[slot];
}

void
lh_ui_list_set_pointer_row(lh_ui_list_t *self, lh_u8_t slot, lh_ui_object_t *row)
{
    self->pointer_rows[slot] = row;
}

lh_u8_t
lh_ui_list_get_pointer_id(const lh_ui_list_t *self, lh_u8_t slot)
{
    return self->pointer_ids[slot];
}

void
lh_ui_list_set_pointer_id(lh_ui_list_t *self, lh_u8_t slot, lh_u8_t pointer_id)
{
    self->pointer_ids[slot] = pointer_id;
}

const lh_ui_list_virtual_t *
lh_ui_list_get_virtual_source(const lh_ui_list_t *self)
{
    return self->virtual_source;
}

lh_ui_list_virtual_t *
lh_ui_list_get_virtual_source_mut(lh_ui_list_t *self)
{
    return self->virtual_source;
}

void
lh_ui_list_set_virtual_source(lh_ui_list_t *self, lh_ui_list_virtual_t *source)
{
    self->virtual_source = source;
}

void
lh_ui_list_activate_row(lh_ui_object_t *row)
{
    const lh_ui_object_class_t *class = lh_ui_object_get_class(row);
    lh_ui_object_activate_cb activate =
        class == lh_null ? lh_null : lh_ui_object_class_get_activate(class);
    if (activate != lh_null && lh_ui_object_is_enabled(row))
    {
        activate(row);
    }
}

lh_bool_t
lh_ui_list_is_row(const lh_ui_object_t *row)
{
    return (lh_bool_t)(lh_ui_object_is_focusable(row) && lh_ui_object_is_visible(row) &&
                       lh_ui_object_is_enabled(row));
}

void
lh_ui_list_arrange_object(lh_ui_object_t *object)
{
    lh_ui_scroll_view_apply((lh_ui_scroll_view_t *)object);
}

const lh_u8_t *
lh_ui_list_get_pointer_active(const lh_ui_list_t *self)
{
    return self->pointer_active;
}

lh_u8_t *
lh_ui_list_get_pointer_active_mut(lh_ui_list_t *self)
{
    return self->pointer_active;
}

lh_bool_t
lh_ui_list_is_pointer_active(const lh_ui_list_t *self, lh_u8_t slot)
{
    return (lh_bool_t)lh_ui_list_get_pointer_active(self)[slot];
}

void
lh_ui_list_set_pointer_active(lh_ui_list_t *self, lh_u8_t slot, lh_bool_t active)
{
    lh_ui_list_get_pointer_active_mut(self)[slot] = (lh_u8_t)active;
}

lh_ui_object_t *
lh_ui_list_move_focus_object(lh_ui_object_t *scope, const lh_ui_object_t *focused,
                             lh_u8_t direction)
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

lh_ui_object_t *
lh_ui_list_get_object_mut(lh_ui_list_t *self)
{
    return lh_ui_scroll_view_get_object_mut(lh_ui_list_get_view_mut(self));
}

const lh_ui_object_t *
lh_ui_list_get_object_const(const lh_ui_list_t *self)
{
    return lh_ui_scroll_view_get_object_const(lh_ui_list_get_view(self));
}

lh_u16_t
lh_ui_list_get_scroll_offset(const lh_ui_list_t *self)
{
    return lh_ui_scroll_view_get_offset(lh_ui_list_get_view(self));
}

void
lh_ui_list_set_gap(lh_ui_list_t *self, lh_u16_t gap)
{
    lh_ui_scroll_view_set_gap(lh_ui_list_get_view_mut(self), gap);
}

void
lh_ui_list_set_padding(lh_ui_list_t *self, lh_u16_t top, lh_u16_t right, lh_u16_t bottom,
                       lh_u16_t left)
{
    lh_ui_scroll_view_set_padding(lh_ui_list_get_view_mut(self), top, right, bottom, left);
}

lh_u8_t
lh_ui_list_get_pointer_slot(const lh_ui_list_t *self, lh_u8_t pointer_id)
{
    lh_u8_t i;
    for (i = 0; i < LH_UI_SCENE_POINTER_CAPACITY; ++i)
    {
        if (lh_ui_list_is_pointer_active(self, i) &&
            lh_ui_list_get_pointer_id(self, i) == pointer_id)
        {
            return i;
        }
    }
    return LH_UI_SCENE_POINTER_CAPACITY;
}

lh_u8_t
lh_ui_list_find_free_pointer_slot(const lh_ui_list_t *self)
{
    lh_u8_t i;
    for (i = 0; i < LH_UI_SCENE_POINTER_CAPACITY; ++i)
    {
        if (!lh_ui_list_is_pointer_active(self, i))
        {
            return i;
        }
    }
    return LH_UI_SCENE_POINTER_CAPACITY;
}

lh_ui_object_t *
lh_ui_list_get_row(const lh_ui_list_t *self, const lh_ui_object_t *target)
{
    const lh_ui_object_t *row = target;
    const lh_ui_object_t *list = lh_ui_list_get_object_const(self);
    while (row != lh_null && lh_ui_object_get_parent(row) != list)
    {
        row = lh_ui_object_get_parent(row);
    }
    return row == lh_null ? lh_null : (lh_ui_object_t *)row;
}

static const lh_ui_object_class_t lh_ui_list_class = {lh_null,
                                                      lh_ui_list_arrange_object,
                                                      lh_null,
                                                      lh_ui_list_move_focus_object,
                                                      lh_ui_list_pointer_object,
                                                      lh_null,
                                                      lh_ui_scroll_view_focus_child,
                                                      lh_null,
                                                      lh_null,
                                                      lh_null};

void
lh_ui_list_set_object_class(lh_ui_list_t *self, const lh_ui_object_class_t *object_class)
{
    lh_ui_object_set_class(lh_ui_list_get_object_mut(self), object_class);
}

lh_bool_t
lh_ui_list_try_set_selected(lh_ui_list_t *self, lh_ui_scene_t *scene, lh_ui_object_t *row)
{
    if (lh_ui_object_get_parent(row) != lh_ui_list_get_object_mut(self))
    {
        return lh_bool_false;
    }
    if (!lh_ui_scene_try_set_focus(scene, row))
    {
        return lh_bool_false;
    }
    lh_ui_scroll_view_ensure_visible(lh_ui_list_get_view_mut(self), row);
    return lh_bool_true;
}

lh_bool_t
lh_ui_list_pointer_object(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                          lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
{
    lh_ui_list_t *self = (lh_ui_list_t *)object;
    lh_ui_object_t *row;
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
            lh_ui_list_activate_row(row);
        }
        if (slot != LH_UI_SCENE_POINTER_CAPACITY)
        {
            lh_ui_list_set_pointer_row(self, slot, lh_null);
            lh_ui_list_set_pointer_active(self, slot, lh_bool_false);
        }
    }
    else if (action == LH_UI_POINTER_CANCEL && slot != LH_UI_SCENE_POINTER_CAPACITY)
    {
        lh_ui_list_set_pointer_row(self, slot, lh_null);
        lh_ui_list_set_pointer_active(self, slot, lh_bool_false);
    }

    return lh_ui_scroll_view_try_handle_pointer(lh_ui_list_get_view_mut(self), scene, target,
                                                action, pointer_id, x, y);
}

void
lh_ui_list_set_default_class(lh_ui_list_t *self)
{
    lh_ui_list_set_object_class(self, &lh_ui_list_class);
}

const lh_ui_object_t *
lh_ui_list_get_selected(const lh_ui_list_t *self, const lh_ui_scene_t *scene)
{
    const lh_ui_object_t *focused = lh_ui_scene_get_focused(scene);
    lh_ui_object_t *row = lh_ui_list_get_row(self, focused);
    return row;
}

void
lh_ui_list_init(lh_ui_list_t *self, const lh_ui_rect_t *bounds, lh_u16_t gap)
{
    lh_ui_scroll_view_init(lh_ui_list_get_view_mut(self), bounds, gap);
    lh_ui_list_set_virtual_source(self, lh_null);
    for (lh_u8_t i = 0; i < LH_UI_SCENE_POINTER_CAPACITY; ++i)
    {
        lh_ui_list_set_pointer_row(self, i, lh_null);
        lh_ui_list_set_pointer_id(self, i, 0);
        lh_ui_list_set_pointer_active(self, i, lh_bool_false);
    }
    lh_ui_list_set_default_class(self);
}
