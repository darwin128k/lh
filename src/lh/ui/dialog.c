/** @file dialog.c @brief Modal overlay composition and focus restoration. */

#include <lh/ui/dialog.h>

static lh_bool_t
lh_ui_dialog_cancel(lh_ui_scene_t *scene, lh_ui_object_t *object)
{
    return lh_ui_dialog_try_close((lh_ui_dialog_t *)object, scene);
}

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
lh_ui_dialog_get_object(lh_ui_dialog_t *self)
{
    return &self->object;
}

lh_ui_window_t *
lh_ui_dialog_get_window(lh_ui_dialog_t *self)
{
    return &self->window;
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

void
lh_ui_dialog_init(lh_ui_dialog_t *self, const lh_ui_rect_t *bounds, lh_u16_t window_width,
                  lh_u16_t window_height, const char *title, lh_u16_t title_length,
                  const lh_ui_style_t *style, lh_u8_t border_width, lh_u8_t title_height,
                  lh_u16_t gap, lh_u32_t backdrop)
{
    lh_ui_rect_t window_bounds;

    lh_ui_object_init(&self->object, bounds);
    self->previous_focus = lh_null;
    self->previous_focus_scope = lh_null;
    self->window_width = window_width;
    self->window_height = window_height;
    self->backdrop = backdrop;
    self->open = lh_bool_false;
    lh_ui_object_set_class(&self->object, &lh_ui_dialog_class);
    lh_ui_object_set_visible(&self->object, lh_bool_false);
    lh_ui_rect_set(&window_bounds, 0, 0, window_width, window_height);
    lh_ui_window_init(&self->window, &window_bounds, title, title_length, style, border_width,
                      title_height, gap);
    lh_ui_object_try_add_child(&self->object, lh_ui_window_get_object(&self->window));
    lh_ui_dialog_arrange(&self->object);
}

void
lh_ui_dialog_set_backdrop(lh_ui_dialog_t *self, lh_u32_t rgba)
{
    if (self->backdrop == rgba)
    {
        return;
    }
    self->backdrop = rgba;
    lh_ui_object_invalidate(&self->object);
}

lh_bool_t
lh_ui_dialog_try_open(lh_ui_dialog_t *self, lh_ui_scene_t *scene)
{
    if (self->open || lh_ui_object_get_parent(&self->object) == lh_null ||
        !lh_ui_scene_contains(scene, &self->object))
    {
        return lh_bool_false;
    }

    self->previous_focus = (lh_ui_object_t *)lh_ui_scene_get_focused(scene);
    self->previous_focus_scope = (lh_ui_object_t *)lh_ui_scene_get_focus_scope(scene);
    /* A modal must cover siblings added after it, both visually and for hit
       testing. Child order is the scene's z-order, so raise it before opening. */
    lh_ui_object_try_bring_to_front(&self->object);
    lh_ui_object_set_visible(&self->object, lh_bool_true);
    if (!lh_ui_scene_try_set_focus_scope(scene, &self->object))
    {
        lh_ui_object_set_visible(&self->object, lh_bool_false);
        self->previous_focus = lh_null;
        self->previous_focus_scope = lh_null;
        return lh_bool_false;
    }
    self->open = lh_bool_true;
    if (!lh_ui_scene_try_focus_next(scene))
    {
        lh_ui_scene_set_focused(scene, lh_null);
    }
    return lh_bool_true;
}

lh_bool_t
lh_ui_dialog_try_close(lh_ui_dialog_t *self, lh_ui_scene_t *scene)
{
    lh_ui_object_t *scope;
    lh_ui_object_t *focus;

    if (!self->open || !lh_ui_scene_contains(scene, &self->object) ||
        lh_ui_scene_get_focus_scope(scene) != &self->object)
    {
        return lh_bool_false;
    }

    scope = self->previous_focus_scope;
    focus = self->previous_focus;
    lh_ui_scene_set_focused(scene, lh_null);
    lh_ui_object_set_visible(&self->object, lh_bool_false);
    if (scope != lh_null &&
        (!lh_ui_scene_contains(scene, scope) || !lh_ui_scene_is_enabled_chain(scope)))
    {
        scope = lh_null;
    }
    if (!lh_ui_scene_try_set_focus_scope(scene, scope))
    {
        lh_ui_scene_try_set_focus_scope(scene, lh_null);
    }
    self->previous_focus = lh_null;
    self->previous_focus_scope = lh_null;
    self->open = lh_bool_false;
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
        lh_ui_object_get_bounds(lh_ui_window_get_object(&self->window));
    lh_s32_t x = 0, y = 0;
    lh_ui_rect_t window_bounds;

    /* Preserve an interactively resized embedded window across later layout
       passes; the dialog owns centering, not the window's current dimensions. */
    self->window_width = lh_ui_rect_get_width(current_window);
    self->window_height = lh_ui_rect_get_height(current_window);
    if (self->window_width < lh_ui_rect_get_width(bounds))
    {
        x = (lh_ui_rect_get_width(bounds) - self->window_width) / 2;
    }
    if (self->window_height < lh_ui_rect_get_height(bounds))
    {
        y = (lh_ui_rect_get_height(bounds) - self->window_height) / 2;
    }
    lh_ui_rect_set(&window_bounds, (lh_s16_t)x, (lh_s16_t)y, self->window_width,
                   self->window_height);
    lh_ui_object_set_layout_bounds(lh_ui_window_get_object(&self->window), &window_bounds);
}

void
lh_ui_dialog_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                   const lh_ui_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_dialog_t *self = (const lh_ui_dialog_t *)object;
    (void)focused;
    lh_ui_painter_fill_rect(painter, bounds, self->backdrop);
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
