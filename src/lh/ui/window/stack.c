/** @file stack.c @brief Window stacking and active focus scope. */

#include <lh/ui/window/stack.h>

#include <lh/core/util/addr.h>

lh_ui_object_t *
lh_ui_window_stack_get_object_mut(lh_ui_window_stack_t *self)
{
    return &self->object;
}

const lh_ui_window_t *
lh_ui_window_stack_get_active(const lh_ui_window_stack_t *self)
{
    return self->active;
}

lh_ui_window_t *
lh_ui_window_stack_get_active_mut(lh_ui_window_stack_t *self)
{
    return self->active;
}

const lh_ui_object_t *
lh_ui_window_stack_get_object(const lh_ui_window_stack_t *self)
{
    return lh_addr_of(self->object);
}

void
lh_ui_window_stack_set_active(lh_ui_window_stack_t *self, lh_ui_window_t *active)
{
    self->active = active;
}

const lh_ui_object_t *
lh_ui_window_stack_get_object_const(const lh_ui_window_stack_t *self)
{
    return lh_ui_window_stack_get_object(self);
}

void
lh_ui_window_stack_init(lh_ui_window_stack_t *self, const lh_ui_rect_t *bounds)
{
    lh_ui_object_init(lh_ui_window_stack_get_object_mut(self), bounds);
    lh_ui_window_stack_set_active(self, lh_null);
}

lh_bool_t
lh_ui_window_stack_try_add(lh_ui_window_stack_t *self, lh_ui_window_t *window)
{
    return lh_ui_object_try_add_child(lh_ui_window_stack_get_object_mut(self),
                                      lh_ui_window_get_object_mut(window));
}

lh_bool_t
lh_ui_window_stack_try_activate(lh_ui_window_stack_t *self, lh_ui_scene_t *scene,
                                lh_ui_window_t *window)
{
    lh_ui_object_t *object = lh_ui_window_get_object_mut(window);
    const lh_ui_object_t *current;
    lh_bool_t found = lh_bool_false;

    if (lh_ui_object_get_parent(object) != lh_ui_window_stack_get_object_mut(self) ||
        lh_ui_scene_get_root(scene) != lh_ui_window_stack_get_object_mut(self) ||
        !lh_ui_object_is_visible(object) || !lh_ui_object_is_enabled(object))
    {
        return lh_bool_false;
    }
    for (current = lh_ui_object_get_first_child(lh_ui_window_stack_get_object_mut(self));
         current != lh_null; current = lh_ui_object_get_next_sibling(current))
    {
        if (current == object)
        {
            found = lh_bool_true;
            break;
        }
    }
    if (!found || !lh_ui_scene_try_set_focus_scope(scene, object) ||
        !lh_ui_object_try_bring_to_front(object))
    {
        return lh_bool_false;
    }
    lh_ui_window_stack_set_active(self, window);
    if (lh_ui_scene_get_focused(scene) == lh_null)
    {
        lh_ui_scene_try_focus_next(scene);
    }
    return lh_bool_true;
}

lh_bool_t
lh_ui_window_stack_try_close_active(lh_ui_window_stack_t *self, lh_ui_scene_t *scene)
{
    const lh_ui_object_t *current;
    lh_ui_object_t *next_active = lh_null;
    lh_ui_window_t *active = lh_ui_window_stack_get_active_mut(self);
    lh_ui_object_t *active_object =
        active == lh_null ? lh_null : lh_ui_window_get_object_mut(active);

    if (active == lh_null ||
        lh_ui_scene_get_root(scene) != lh_ui_window_stack_get_object_mut(self) ||
        lh_ui_object_get_parent(active_object) != lh_ui_window_stack_get_object_mut(self) ||
        lh_ui_scene_get_focus_scope(scene) != active_object)
    {
        return lh_bool_false;
    }
    lh_ui_scene_try_set_focus(scene, lh_null);
    lh_ui_scene_try_set_focus_scope(scene, lh_null);
    if (!lh_ui_object_try_remove_child(lh_ui_window_stack_get_object_mut(self), active_object))
    {
        return lh_bool_false;
    }
    for (current = lh_ui_object_get_first_child(lh_ui_window_stack_get_object_mut(self));
         current != lh_null; current = lh_ui_object_get_next_sibling(current))
    {
        next_active = (lh_ui_object_t *)current;
    }
    lh_ui_window_stack_set_active(self, lh_null);
    if (next_active != lh_null)
    {
        return lh_ui_window_stack_try_activate(self, scene, (lh_ui_window_t *)next_active);
    }
    return lh_bool_true;
}

void
lh_ui_window_stack_close_active_callback(lh_ui_scene_t *scene, lh_ui_window_t *window,
                                         void *context)
{
    lh_ui_window_stack_t *self = (lh_ui_window_stack_t *)context;
    if (self == lh_null || scene == lh_null || window == lh_null ||
        lh_ui_window_stack_get_active(self) != window)
    {
        return;
    }
    lh_ui_window_stack_try_close_active(self, scene);
}
