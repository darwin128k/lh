/** @file dialog.c @brief Modal overlay composition and focus restoration. */

#include <lh/ui/dialog.h>

#include <lh/core/util/addr.h>

static const lh_ui_object_class_t lh_ui_dialog_class = {lh_ui_dialog_paint,
                                                        lh_ui_dialog_arrange,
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

lh_u32_t
lh_ui_dialog_get_backdrop(const lh_ui_dialog_t *self)
{
    return self->backdrop;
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

lh_ui_window_t *
lh_ui_dialog_get_window_mut(lh_ui_dialog_t *self)
{
    return lh_addr_of(self->window);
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

lh_u16_t
lh_ui_dialog_get_window_width(const lh_ui_dialog_t *self)
{
    return self->window_width;
}

void
lh_ui_dialog_set_window_width(lh_ui_dialog_t *self, lh_u16_t window_width)
{
    self->window_width = window_width;
}

lh_u16_t
lh_ui_dialog_get_window_height(const lh_ui_dialog_t *self)
{
    return self->window_height;
}

void
lh_ui_dialog_set_window_height(lh_ui_dialog_t *self, lh_u16_t window_height)
{
    self->window_height = window_height;
}

void
lh_ui_dialog_set_open(lh_ui_dialog_t *self, lh_bool_t open)
{
    self->open = open;
}

void
lh_ui_dialog_set_backdrop(lh_ui_dialog_t *self, lh_u32_t backdrop)
{
    self->backdrop = backdrop;
}

void
lh_ui_dialog_change_backdrop(lh_ui_dialog_t *self, lh_u32_t rgba)
{
    if (lh_ui_dialog_get_backdrop(self) == rgba)
    {
        return;
    }
    lh_ui_dialog_set_backdrop(self, rgba);
    lh_ui_object_invalidate(lh_ui_dialog_get_object_mut(self));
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
lh_ui_dialog_arrange(lh_ui_object_t *object)
{
    lh_ui_dialog_t *self = (lh_ui_dialog_t *)object;
    const lh_ui_rect_t *bounds = lh_ui_object_get_bounds(object);
    const lh_ui_rect_t *current_window =
        lh_ui_object_get_bounds(lh_ui_window_get_object_mut(lh_ui_dialog_get_window_mut(self)));
    lh_s32_t x = 0, y = 0;
    lh_ui_rect_t window_bounds;

    /* Preserve an interactively resized embedded window across later layout
       passes; the dialog owns centering, not the window's current dimensions. */
    lh_ui_dialog_set_window_width(self, lh_ui_rect_get_width(current_window));
    lh_ui_dialog_set_window_height(self, lh_ui_rect_get_height(current_window));
    if (lh_ui_dialog_get_window_width(self) < lh_ui_rect_get_width(bounds))
    {
        x = (lh_ui_rect_get_width(bounds) - lh_ui_dialog_get_window_width(self)) / 2;
    }
    if (lh_ui_dialog_get_window_height(self) < lh_ui_rect_get_height(bounds))
    {
        y = (lh_ui_rect_get_height(bounds) - lh_ui_dialog_get_window_height(self)) / 2;
    }
    lh_ui_rect_set(&window_bounds, (lh_s16_t)x, (lh_s16_t)y, lh_ui_dialog_get_window_width(self),
                   lh_ui_dialog_get_window_height(self));
    lh_ui_object_set_layout_bounds(lh_ui_window_get_object_mut(lh_ui_dialog_get_window_mut(self)),
                                   &window_bounds);
}

void
lh_ui_dialog_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                   const lh_ui_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_dialog_t *self = (const lh_ui_dialog_t *)object;
    (void)focused;
    lh_ui_painter_fill_rect(painter, bounds, lh_ui_dialog_get_backdrop(self));
}

lh_bool_t
lh_ui_dialog_cancel(lh_ui_scene_t *scene, lh_ui_object_t *object)
{
    return lh_ui_dialog_try_close((lh_ui_dialog_t *)object, scene);
}

void
lh_ui_dialog_init(lh_ui_dialog_t *self, const lh_ui_rect_t *bounds, lh_u16_t window_width,
                  lh_u16_t window_height, const char *title, lh_u16_t title_length,
                  const lh_ui_style_t *style, lh_u8_t border_width, lh_u8_t title_height,
                  lh_u16_t gap, lh_u32_t backdrop)
{
    lh_ui_rect_t window_bounds;

    lh_ui_object_init(lh_ui_dialog_get_object_mut(self), bounds);
    lh_ui_dialog_set_previous_focus(self, lh_null);
    lh_ui_dialog_set_previous_focus_scope(self, lh_null);
    lh_ui_dialog_set_window_width(self, window_width);
    lh_ui_dialog_set_window_height(self, window_height);
    lh_ui_dialog_set_backdrop(self, backdrop);
    lh_ui_dialog_set_open(self, lh_bool_false);
    lh_ui_object_set_class(lh_ui_dialog_get_object_mut(self), &lh_ui_dialog_class);
    lh_ui_object_set_visible(lh_ui_dialog_get_object_mut(self), lh_bool_false);
    lh_ui_rect_set(&window_bounds, 0, 0, window_width, window_height);
    lh_ui_window_init(lh_ui_dialog_get_window_mut(self), &window_bounds, title, title_length, style,
                      border_width, title_height, gap);
    lh_ui_object_try_add_child(lh_ui_dialog_get_object_mut(self),
                               lh_ui_window_get_object_mut(lh_ui_dialog_get_window_mut(self)));
    lh_ui_dialog_arrange(lh_ui_dialog_get_object_mut(self));
}
