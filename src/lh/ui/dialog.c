/** @file dialog.c @brief Implementation of `lh/ui/dialog.h`. */

#include <lh/ui/dialog.h>

#include <lh/ui/box.h>

static const lh_ui_object_class_t lh_ui_dialog_class = {lh_ui_box_paint_object,
                                                        lh_ui_box_arrange_center,
                                                        lh_null,
                                                        lh_null,
                                                        lh_ui_dialog_pointer,
                                                        lh_null,
                                                        lh_null,
                                                        lh_ui_dialog_cancel,
                                                        lh_null,
                                                        lh_null};

lh_ui_object_t *
lh_ui_dialog_get_object_mut(lh_ui_dialog_t *self)
{
    return &self->object;
}

lh_bool_t
lh_ui_dialog_is_open(const lh_ui_dialog_t *self)
{
    return self->open;
}

lh_bool_t
lh_ui_dialog_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                     lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
{
    (void)scene;
    (void)object;
    (void)target;
    (void)pointer_id;
    (void)action;
    (void)x;
    (void)y;
    return lh_bool_true;
}

lh_ui_object_t *
lh_ui_dialog_get_previous_focus(const lh_ui_dialog_t *self)
{
    return self->previous_focus;
}

void
lh_ui_dialog_set_previous_focus(lh_ui_dialog_t *self, lh_ui_object_t *previous_focus)
{
    self->previous_focus = previous_focus;
}

lh_ui_object_t *
lh_ui_dialog_get_previous_focus_scope(const lh_ui_dialog_t *self)
{
    return self->previous_focus_scope;
}

void
lh_ui_dialog_set_previous_focus_scope(lh_ui_dialog_t *self, lh_ui_object_t *previous_focus_scope)
{
    self->previous_focus_scope = previous_focus_scope;
}

void
lh_ui_dialog_set_open(lh_ui_dialog_t *self, lh_bool_t open)
{
    self->open = open;
}

lh_bool_t
lh_ui_dialog_try_open(lh_ui_dialog_t *self, lh_ui_scene_t *scene)
{
    if (lh_ui_dialog_is_open(self) ||
        lh_ui_object_get_parent(lh_ui_dialog_get_object_mut(self)) == lh_null ||
        !lh_ui_scene_contains(scene, lh_ui_dialog_get_object_mut(self)))
    {
        return lh_bool_false;
    }

    lh_ui_dialog_set_previous_focus(self, (lh_ui_object_t *)lh_ui_scene_get_focused(scene));
    lh_ui_dialog_set_previous_focus_scope(self,
                                          (lh_ui_object_t *)lh_ui_scene_get_focus_scope(scene));
    /* A modal must cover siblings added after it, both visually and for hit
       testing. Child order is the scene's z-order, so raise it before opening. */
    lh_ui_object_try_bring_to_front(lh_ui_dialog_get_object_mut(self));
    lh_ui_object_set_visible(lh_ui_dialog_get_object_mut(self), lh_bool_true);
    if (!lh_ui_scene_try_set_focus_scope(scene, lh_ui_dialog_get_object_mut(self)))
    {
        lh_ui_object_set_visible(lh_ui_dialog_get_object_mut(self), lh_bool_false);
        lh_ui_dialog_set_previous_focus(self, lh_null);
        lh_ui_dialog_set_previous_focus_scope(self, lh_null);
        return lh_bool_false;
    }
    lh_ui_dialog_set_open(self, lh_bool_true);
    if (!lh_ui_scene_try_focus_next(scene))
    {
        lh_ui_scene_change_focused(scene, lh_null);
    }
    return lh_bool_true;
}

lh_bool_t
lh_ui_dialog_try_close(lh_ui_dialog_t *self, lh_ui_scene_t *scene)
{
    lh_ui_object_t *scope;
    lh_ui_object_t *focus;

    if (!lh_ui_dialog_is_open(self) ||
        !lh_ui_scene_contains(scene, lh_ui_dialog_get_object_mut(self)) ||
        lh_ui_scene_get_focus_scope(scene) != lh_ui_dialog_get_object_mut(self))
    {
        return lh_bool_false;
    }

    scope = lh_ui_dialog_get_previous_focus_scope(self);
    focus = lh_ui_dialog_get_previous_focus(self);
    lh_ui_scene_change_focused(scene, lh_null);
    lh_ui_object_set_visible(lh_ui_dialog_get_object_mut(self), lh_bool_false);
    if (scope != lh_null &&
        (!lh_ui_scene_contains(scene, scope) || !lh_ui_scene_is_enabled_chain(scope)))
    {
        scope = lh_null;
    }
    if (!lh_ui_scene_try_set_focus_scope(scene, scope))
    {
        lh_ui_scene_try_set_focus_scope(scene, lh_null);
    }
    lh_ui_dialog_set_previous_focus(self, lh_null);
    lh_ui_dialog_set_previous_focus_scope(self, lh_null);
    lh_ui_dialog_set_open(self, lh_bool_false);
    if (focus != lh_null && lh_ui_scene_is_eligible(scene, focus))
    {
        lh_ui_scene_try_set_focus(scene, focus);
    }
    return lh_bool_true;
}

void
lh_ui_dialog_init(lh_ui_dialog_t *self, const lh_math_rect_t *bounds)
{
    lh_ui_object_init(lh_ui_dialog_get_object_mut(self), bounds);
    lh_ui_object_set_class(lh_ui_dialog_get_object_mut(self), &lh_ui_dialog_class);
    lh_ui_object_set_visible(lh_ui_dialog_get_object_mut(self), lh_bool_false);
    lh_ui_dialog_set_previous_focus(self, lh_null);
    lh_ui_dialog_set_previous_focus_scope(self, lh_null);
    lh_ui_dialog_set_open(self, lh_bool_false);
}

lh_bool_t
lh_ui_dialog_cancel(lh_ui_scene_t *scene, lh_ui_object_t *object)
{
    return lh_ui_dialog_try_close((lh_ui_dialog_t *)object, scene);
}
