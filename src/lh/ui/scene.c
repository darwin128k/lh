/** @file scene.c @brief Root object and focus traversal for a UI scene. */

#include <lh/ui/scene.h>

#include <lh/core/size.h>
#include <lh/core/util/addr.h>
#include <lh/ui/scene/paint/clip.h>
#include <lh/core/util/interval.h>

const lh_ui_object_t *
lh_ui_scene_get_root(const lh_ui_scene_t *self)
{
    return self->root;
}

lh_ui_object_t *
lh_ui_scene_get_root_mut(lh_ui_scene_t *self)
{
    return self->root;
}

const lh_ui_object_t *
lh_ui_scene_get_focused(const lh_ui_scene_t *self)
{
    return self->focused;
}

const lh_ui_object_t *
lh_ui_scene_get_hovered(const lh_ui_scene_t *self)
{
    return self->hovered;
}

lh_ui_object_t *
lh_ui_scene_get_hovered_mut(lh_ui_scene_t *self)
{
    return self->hovered;
}

const lh_ui_object_t *
lh_ui_scene_get_focus_scope(const lh_ui_scene_t *self)
{
    return self->focus_scope;
}

const lh_ui_theme_t *
lh_ui_scene_get_theme_ref(const lh_ui_scene_t *self)
{
    return self->theme_ref;
}

lh_ui_scene_navigation_mode_t
lh_ui_scene_get_navigation_mode(const lh_ui_scene_t *self)
{
    return (lh_ui_scene_navigation_mode_t)self->navigation_mode;
}

lh_ui_scene_paint_dispatch_cb
lh_ui_scene_get_paint_dispatch(const lh_ui_scene_t *self)
{
    return self->paint_dispatch;
}

void *
lh_ui_scene_get_paint_dispatch_context(const lh_ui_scene_t *self)
{
    return self->paint_dispatch_context;
}

void
lh_ui_scene_set_theme_ref(lh_ui_scene_t *self, const lh_ui_theme_t *theme)
{
    self->theme_ref = theme;
}

lh_bool_t
lh_ui_scene_is_in_subtree(const lh_ui_object_t *subtree, const lh_ui_object_t *object)
{
    for (; object != lh_null; object = lh_ui_object_get_parent(object))
    {
        if (object == subtree)
        {
            return lh_bool_true;
        }
    }
    return lh_bool_false;
}

const lh_ui_object_t *
lh_ui_scene_next_depth_first(const lh_ui_object_t *root, const lh_ui_object_t *object)
{
    const lh_ui_object_t *next = lh_ui_object_get_first_child(object);

    if (next != lh_null)
    {
        return next;
    }
    while (object != root)
    {
        next = lh_ui_object_get_next_sibling(object);
        if (next != lh_null)
        {
            return next;
        }
        object = lh_ui_object_get_parent(object);
    }
    return lh_null;
}

const lh_ui_object_t *
lh_ui_scene_previous_depth_first(const lh_ui_object_t *root, const lh_ui_object_t *object)
{
    const lh_ui_object_t *parent;
    const lh_ui_object_t *sibling;
    const lh_ui_object_t *previous = lh_null;

    if (object == root)
    {
        object = root;
        while (lh_ui_object_get_first_child(object) != lh_null)
        {
            sibling = lh_ui_object_get_first_child(object);
            while (lh_ui_object_get_next_sibling(sibling) != lh_null)
            {
                sibling = lh_ui_object_get_next_sibling(sibling);
            }
            object = sibling;
        }
        return object == root ? lh_null : object;
    }

    parent = lh_ui_object_get_parent(object);
    for (sibling = lh_ui_object_get_first_child(parent); sibling != object;
         sibling = lh_ui_object_get_next_sibling(sibling))
    {
        previous = sibling;
    }
    if (previous == lh_null)
    {
        return parent;
    }

    object = previous;
    while (lh_ui_object_get_first_child(object) != lh_null)
    {
        sibling = lh_ui_object_get_first_child(object);
        while (lh_ui_object_get_next_sibling(sibling) != lh_null)
        {
            sibling = lh_ui_object_get_next_sibling(sibling);
        }
        object = sibling;
    }
    return object;
}

const lh_ui_object_t *
lh_ui_scene_next_after_subtree(const lh_ui_object_t *root, const lh_ui_object_t *object)
{
    const lh_ui_object_t *next;

    while (object != root)
    {
        next = lh_ui_object_get_next_sibling(object);
        if (next != lh_null)
        {
            return next;
        }
        object = lh_ui_object_get_parent(object);
    }
    return lh_null;
}

lh_u8_t
lh_ui_scene_get_composite_opacity(const lh_ui_object_t *object, lh_u8_t parent_opacity)
{
    const lh_ui_style_t *style = lh_ui_object_get_style(object);
    lh_u16_t opacity = parent_opacity;
    if (style != lh_null)
    {
        opacity = (lh_u16_t)((opacity * lh_ui_style_get_opacity(style) + 127u) / 255u);
    }
    return (lh_u8_t)opacity;
}

void
lh_ui_scene_set_root(lh_ui_scene_t *self, lh_ui_object_t *root)
{
    self->root = root;
}

void
lh_ui_scene_set_paint_dispatch_context(lh_ui_scene_t *self, void *paint_dispatch_context)
{
    self->paint_dispatch_context = paint_dispatch_context;
}

void
lh_ui_scene_set_focus_scope(lh_ui_scene_t *self, lh_ui_object_t *focus_scope)
{
    self->focus_scope = focus_scope;
}

lh_u8_t
lh_ui_scene_get_hovered_pointer_id(const lh_ui_scene_t *self)
{
    return self->hovered_pointer_id;
}

void
lh_ui_scene_set_hovered_pointer_id(lh_ui_scene_t *self, lh_u8_t hovered_pointer_id)
{
    self->hovered_pointer_id = hovered_pointer_id;
}

lh_u8_t
lh_ui_scene_get_has_hovered_pointer(const lh_ui_scene_t *self)
{
    return self->has_hovered_pointer;
}

void
lh_ui_scene_set_has_hovered_pointer(lh_ui_scene_t *self, lh_u8_t has_hovered_pointer)
{
    self->has_hovered_pointer = has_hovered_pointer;
}

lh_ui_object_t *const *
lh_ui_scene_get_pointer_target(const lh_ui_scene_t *self)
{
    return self->pointer_target;
}

lh_ui_object_t **
lh_ui_scene_get_pointer_target_mut(lh_ui_scene_t *self)
{
    return self->pointer_target;
}

lh_ui_object_t *const *
lh_ui_scene_get_pointer_capture(const lh_ui_scene_t *self)
{
    return self->pointer_capture;
}

lh_ui_object_t **
lh_ui_scene_get_pointer_capture_mut(lh_ui_scene_t *self)
{
    return self->pointer_capture;
}

const lh_u8_t *
lh_ui_scene_get_pointer_ids(const lh_ui_scene_t *self)
{
    return self->pointer_ids;
}

lh_u8_t *
lh_ui_scene_get_pointer_ids_mut(lh_ui_scene_t *self)
{
    return self->pointer_ids;
}

const lh_u8_t *
lh_ui_scene_get_pointer_active(const lh_ui_scene_t *self)
{
    return self->pointer_active;
}

lh_u8_t *
lh_ui_scene_get_pointer_active_mut(lh_ui_scene_t *self)
{
    return self->pointer_active;
}

const lh_u8_t *
lh_ui_scene_get_pointer_pressed(const lh_ui_scene_t *self)
{
    return self->pointer_pressed;
}

lh_u8_t *
lh_ui_scene_get_pointer_pressed_mut(lh_ui_scene_t *self)
{
    return self->pointer_pressed;
}

lh_u8_t
lh_ui_scene_get_repeat_action(const lh_ui_scene_t *self)
{
    return self->repeat_action;
}

void
lh_ui_scene_set_repeat_action(lh_ui_scene_t *self, lh_u8_t repeat_action)
{
    self->repeat_action = repeat_action;
}

lh_u8_t
lh_ui_scene_get_repeat_counter(const lh_ui_scene_t *self)
{
    return self->repeat_counter;
}

void
lh_ui_scene_set_repeat_counter(lh_ui_scene_t *self, lh_u8_t repeat_counter)
{
    self->repeat_counter = repeat_counter;
}

void
lh_ui_scene_set_paint_dispatch(lh_ui_scene_t *self, lh_ui_scene_paint_dispatch_cb paint_dispatch)
{
    self->paint_dispatch = paint_dispatch;
}

void
lh_ui_scene_set_focused(lh_ui_scene_t *self, lh_ui_object_t *focused)
{
    self->focused = focused;
}

void
lh_ui_scene_set_hovered(lh_ui_scene_t *self, lh_ui_object_t *hovered)
{
    self->hovered = hovered;
}

void
lh_ui_scene_set_navigation_mode(lh_ui_scene_t *self, lh_u8_t navigation_mode)
{
    self->navigation_mode = navigation_mode;
}

void
lh_ui_scene_set_navigation_mode_v(lh_ui_scene_t *self, lh_ui_scene_navigation_mode_t mode)
{
    if (mode == LH_UI_SCENE_NAVIGATION_TREE || mode == LH_UI_SCENE_NAVIGATION_SPATIAL)
    {
        lh_ui_scene_set_navigation_mode(self, (lh_u8_t)mode);
    }
}

void
lh_ui_scene_change_focused(lh_ui_scene_t *self, lh_ui_object_t *object)
{
    lh_ui_object_t *current;
    const lh_ui_object_class_t *class;
    lh_ui_object_focus_child_cb focus_child;

    if (lh_ui_scene_get_focused(self) == object)
    {
        return;
    }
    if (lh_ui_scene_get_focused(self) != lh_null)
    {
        lh_ui_object_invalidate(lh_ui_scene_get_focused(self));
    }
    lh_ui_scene_set_focused(self, object);
    if (lh_ui_scene_get_focused(self) != lh_null)
    {
        lh_ui_object_invalidate(lh_ui_scene_get_focused(self));
    }
    for (current = object; current != lh_null;
         current = (lh_ui_object_t *)lh_ui_object_get_parent(current))
    {
        class = lh_ui_object_get_class(current);
        focus_child = class == lh_null ? lh_null : lh_ui_object_class_get_focus_child(class);
        if (focus_child != lh_null)
        {
            focus_child(current, object);
        }
    }
}

const lh_ui_theme_t *
lh_ui_scene_get_theme(const lh_ui_scene_t *self)
{
    return lh_ui_scene_get_theme_ref(self);
}

void
lh_ui_scene_bind_paint_dispatch(lh_ui_scene_t *self, lh_ui_scene_paint_dispatch_cb dispatch,
                                void *context)
{
    lh_ui_scene_set_paint_dispatch(self, dispatch);
    lh_ui_scene_set_paint_dispatch_context(self, dispatch == lh_null ? lh_null : context);
}

void
lh_ui_scene_set_damage(lh_ui_scene_t *self, lh_ui_damage_t *damage)
{
    lh_ui_object_change_damage(lh_ui_scene_get_root_mut(self), damage);
}

lh_bool_t
lh_ui_scene_is_revealable(const lh_ui_scene_t *self, const lh_ui_object_t *object)
{
    const lh_ui_object_t *current;
    const lh_ui_object_class_t *class;

    for (current = object; current != lh_null; current = lh_ui_object_get_parent(current))
    {
        class = lh_ui_object_get_class(current);
        if (class != lh_null && lh_ui_object_class_get_focus_child(class) != lh_null)
        {
            return lh_bool_true;
        }
        if (current == lh_ui_scene_get_root(self))
        {
            break;
        }
    }
    return lh_bool_false;
}

lh_bool_t
lh_ui_scene_contains(const lh_ui_scene_t *self, const lh_ui_object_t *object)
{
    const lh_ui_object_t *current;

    for (current = object; current != lh_null; current = lh_ui_object_get_parent(current))
    {
        if (current == lh_ui_scene_get_root(self))
        {
            return lh_bool_true;
        }
    }
    return lh_bool_false;
}

lh_bool_t
lh_ui_scene_try_get_absolute_bounds(const lh_ui_scene_t *self, const lh_ui_object_t *object,
                                    lh_math_rect_t *bounds)
{
    const lh_ui_object_t *current = object;
    const lh_ui_object_t *parent;
    const lh_math_rect_t *local;
    lh_s32_t x = 0;
    lh_s32_t y = 0;

    while (current != lh_null)
    {
        local = lh_ui_object_get_bounds(current);
        x += lh_math_rect_get_x(local);
        y += lh_math_rect_get_y(local);
        if (current == lh_ui_scene_get_root(self))
        {
            if (!lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, x) ||
                !lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, y))
            {
                return lh_bool_false;
            }
            lh_math_rect_init(bounds, (lh_s16_t)x, (lh_s16_t)y,
                           lh_math_rect_get_width(lh_ui_object_get_bounds(object)),
                           lh_math_rect_get_height(lh_ui_object_get_bounds(object)));
            return lh_bool_true;
        }
        parent = lh_ui_object_get_parent(current);
        if (parent == lh_null)
        {
            return lh_bool_false;
        }
        x += lh_ui_object_get_children_offset_x(parent);
        y += lh_ui_object_get_children_offset_y(parent);
        current = parent;
    }
    return lh_bool_false;
}

lh_bool_t
lh_ui_scene_try_get_visual_clip(const lh_ui_scene_t *self, const lh_ui_object_t *object,
                                const lh_math_rect_t *viewport, const lh_math_rect_t *local_visual,
                                lh_math_rect_t *bounds, lh_math_rect_t *clip)
{
    const lh_ui_object_t *current = object;
    const lh_ui_object_t *parent;
    const lh_math_rect_t *local;
    lh_math_rect_t ancestor;
    lh_s32_t x = 0, y = 0, relative_x = 0, relative_y = 0;

    /* Each ancestor is intersected in the object's local coordinate space. */
    local = lh_ui_object_get_bounds(object);
    if (local_visual == lh_null)
    {
        lh_math_rect_init(clip, 0, 0, lh_math_rect_get_width(local), lh_math_rect_get_height(local));
    }
    else
    {
        lh_math_rect_init(clip, lh_math_rect_get_x(local_visual), lh_math_rect_get_y(local_visual),
                       lh_math_rect_get_width(local_visual), lh_math_rect_get_height(local_visual));
        relative_x = lh_math_rect_get_x(local_visual);
        relative_y = lh_math_rect_get_y(local_visual);
    }
    x = lh_math_rect_get_x(local);
    y = lh_math_rect_get_y(local);
    if (lh_math_rect_is_empty(clip))
    {
        return lh_bool_false;
    }
    while (current != lh_ui_scene_get_root(self))
    {
        parent = lh_ui_object_get_parent(current);
        if (parent == lh_null)
        {
            return lh_bool_false;
        }
        lh_s16_t offset_x = lh_ui_object_get_children_offset_x(parent);
        lh_s16_t offset_y = lh_ui_object_get_children_offset_y(parent);
        relative_x -= (lh_s32_t)lh_math_rect_get_x(local) + offset_x;
        relative_y -= (lh_s32_t)lh_math_rect_get_y(local) + offset_y;
        if (!lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, relative_x) ||
            !lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, relative_y))
        {
            return lh_bool_false;
        }

        current = parent;
        local = lh_ui_object_get_bounds(current);
        lh_math_rect_init(&ancestor, (lh_s16_t)relative_x, (lh_s16_t)relative_y,
                       lh_math_rect_get_width(local), lh_math_rect_get_height(local));
        if (!lh_math_rect_try_get_intersection(clip, &ancestor, clip))
        {
            return lh_bool_false;
        }
        x += (lh_s32_t)lh_math_rect_get_x(local) + offset_x;
        y += (lh_s32_t)lh_math_rect_get_y(local) + offset_y;
    }

    if (!lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, x) ||
        !lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, y))
    {
        return lh_bool_false;
    }
    lh_math_rect_init(bounds, (lh_s16_t)x, (lh_s16_t)y,
                   lh_math_rect_get_width(lh_ui_object_get_bounds(object)),
                   lh_math_rect_get_height(lh_ui_object_get_bounds(object)));

    x += lh_math_rect_get_x(clip);
    y += lh_math_rect_get_y(clip);
    if (!lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, x) ||
        !lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, y))
    {
        return lh_bool_false;
    }
    lh_math_rect_init(&ancestor, (lh_s16_t)x, (lh_s16_t)y, lh_math_rect_get_width(clip),
                   lh_math_rect_get_height(clip));
    return lh_math_rect_try_get_intersection(&ancestor, viewport, clip);
}

/* A paint walk caches the clips of its last few ancestors; deeper branches use the
   general query. */
#define LH_UI_SCENE_PAINT_CLIP_DEPTH 3
#define LH_UI_SCENE_PAINT_CLIP_ORIGIN_LIMIT 8192
#define LH_UI_SCENE_PAINT_CLIP_ORIGIN_FITS(value)                                                  \
    ((lh_u16_t)((value) + (lh_u16_t)LH_UI_SCENE_PAINT_CLIP_ORIGIN_LIMIT) <                         \
     2u * LH_UI_SCENE_PAINT_CLIP_ORIGIN_LIMIT)

void
lh_ui_scene_invoke_paint(const lh_ui_scene_t *scene, lh_ui_object_paint_cb paint,
                         const lh_ui_object_t *object, lh_ui_painter_t *painter,
                         const lh_math_rect_t *bounds, lh_bool_t focused)
{
    if (paint == lh_null)
    {
        return;
    }
    lh_ui_scene_paint_dispatch_cb dispatch = lh_ui_scene_get_paint_dispatch(scene);
    if (dispatch != lh_null)
    {
        dispatch(lh_ui_scene_get_paint_dispatch_context(scene), paint, object, painter, bounds,
                 focused);
    }
    else
    {
        paint(object, painter, bounds, focused);
    }
}

lh_u8_t
lh_ui_scene_get_ancestor_opacity(const lh_ui_object_t *object)
{
    lh_u8_t opacity = 255;
    for (; object != lh_null; object = lh_ui_object_get_parent(object))
    {
        opacity = lh_ui_scene_get_composite_opacity(object, opacity);
    }
    return opacity;
}

void
lh_ui_scene_init(lh_ui_scene_t *self, lh_ui_object_t *root)
{
    lh_ui_scene_set_root(self, root);
    lh_ui_scene_set_theme_ref(self, lh_null);
    lh_ui_object_invalidate_layout(root);
    lh_ui_scene_bind_paint_dispatch(self, lh_null, lh_null);
    lh_ui_scene_set_focused(self, lh_null);
    lh_ui_scene_set_hovered(self, lh_null);
    lh_ui_scene_set_focus_scope(self, lh_null);
    lh_ui_scene_set_hovered_pointer_id(self, 0);
    lh_ui_scene_set_has_hovered_pointer(self, lh_bool_false);
    for (lh_u8_t i = 0; i < LH_UI_SCENE_POINTER_CAPACITY; ++i)
    {
        lh_ui_scene_get_pointer_target_mut(self)[i] = lh_null;
        lh_ui_scene_get_pointer_capture_mut(self)[i] = lh_null;
        lh_ui_scene_get_pointer_ids_mut(self)[i] = 0;
        lh_ui_scene_get_pointer_active_mut(self)[i] = lh_bool_false;
        lh_ui_scene_get_pointer_pressed_mut(self)[i] = lh_bool_false;
    }
    lh_ui_scene_set_repeat_action(self, 0);
    lh_ui_scene_set_repeat_counter(self, 0);
    lh_ui_scene_set_navigation_mode(self, LH_UI_SCENE_NAVIGATION_TREE);
    lh_ui_object_change_damage(root, lh_null);
}

lh_bool_t
lh_ui_scene_is_eligible(const lh_ui_scene_t *self, const lh_ui_object_t *object)
{
    const lh_ui_object_t *current;

    if (!lh_ui_scene_contains(self, object) || !lh_ui_object_is_focusable(object))
    {
        return lh_bool_false;
    }
    for (current = object; current != lh_null; current = lh_ui_object_get_parent(current))
    {
        if (!lh_ui_object_is_visible(current) || !lh_ui_object_is_enabled(current))
        {
            return lh_bool_false;
        }
        if (current == lh_ui_scene_get_focus_scope(self))
        {
            return lh_bool_true;
        }
        if (current == lh_ui_scene_get_root(self))
        {
            return (lh_bool_t)(lh_ui_scene_get_focus_scope(self) == lh_null);
        }
    }
    return lh_bool_false;
}

lh_bool_t
lh_ui_scene_try_get_clip(const lh_ui_scene_t *self, const lh_ui_object_t *object,
                         const lh_math_rect_t *viewport, lh_math_rect_t *bounds, lh_math_rect_t *clip)
{
    return lh_ui_scene_try_get_visual_clip(self, object, viewport, lh_null, bounds, clip);
}

void
lh_ui_scene_sync_styles(lh_ui_scene_t *self)
{
    const lh_ui_object_t *object = lh_ui_scene_get_root(self);

    while (object != lh_null)
    {
        const lh_ui_theme_t *theme = lh_ui_scene_get_theme(self);
        lh_ui_object_set_theme_style((lh_ui_object_t *)object,
                                     theme == lh_null ? lh_null
                                                      : lh_ui_theme_get_style(theme, object));
        lh_ui_object_sync_style((lh_ui_object_t *)object);
        if (lh_ui_object_get_first_child(object) != lh_null)
        {
            object = lh_ui_object_get_first_child(object);
        }
        else
        {
            object = lh_ui_scene_next_after_subtree(lh_ui_scene_get_root(self), object);
        }
    }
}

void
lh_ui_scene_set_theme(lh_ui_scene_t *self, const lh_ui_theme_t *theme)
{
    lh_ui_scene_set_theme_ref(self, theme);
    lh_ui_scene_sync_styles(self);
}

lh_bool_t
lh_ui_scene_try_set_focus_scope(lh_ui_scene_t *self, lh_ui_object_t *scope)
{
    if (scope != lh_null &&
        (!lh_ui_scene_contains(self, scope) || !lh_ui_scene_is_enabled_chain(scope)))
    {
        return lh_bool_false;
    }
    lh_ui_scene_set_focus_scope(self, scope);
    if (lh_ui_scene_get_focused(self) != lh_null &&
        !lh_ui_scene_is_eligible(self, lh_ui_scene_get_focused(self)))
    {
        lh_ui_scene_change_focused(self, lh_null);
    }
    return lh_bool_true;
}

lh_bool_t
lh_ui_scene_try_set_focus(lh_ui_scene_t *self, lh_ui_object_t *object)
{
    if (object == lh_null)
    {
        lh_ui_scene_change_focused(self, lh_null);
        return lh_bool_true;
    }
    if (!lh_ui_scene_is_eligible(self, object))
    {
        return lh_bool_false;
    }
    lh_ui_scene_change_focused(self, object);
    return lh_bool_true;
}

lh_bool_t
lh_ui_scene_try_traverse_focus(lh_ui_scene_t *self, lh_bool_t forward)
{
    const lh_ui_object_t *previous_focus = lh_ui_scene_get_focused(self);
    const lh_ui_object_t *start;
    const lh_ui_object_t *current;

    if (previous_focus != lh_null && lh_ui_scene_contains(self, previous_focus))
    {
        start = forward
                    ? lh_ui_scene_next_depth_first(lh_ui_scene_get_root(self), previous_focus)
                    : lh_ui_scene_previous_depth_first(lh_ui_scene_get_root(self), previous_focus);
        if (start == lh_null)
        {
            start = forward ? lh_ui_scene_get_root(self)
                            : lh_ui_scene_previous_depth_first(lh_ui_scene_get_root(self),
                                                               lh_ui_scene_get_root(self));
        }
    }
    else
    {
        start = forward ? lh_ui_scene_get_root(self)
                        : lh_ui_scene_previous_depth_first(lh_ui_scene_get_root(self),
                                                           lh_ui_scene_get_root(self));
    }
    if (start == lh_null)
    {
        lh_ui_scene_change_focused(self, lh_null);
        return lh_bool_false;
    }

    current = start;
    do
    {
        if (current == previous_focus)
        {
            if (lh_ui_scene_is_eligible(self, current))
            {
                return lh_bool_false;
            }
            break;
        }
        if (lh_ui_scene_is_eligible(self, current))
        {
            lh_ui_scene_change_focused(self, (lh_ui_object_t *)current);
            return lh_bool_true;
        }
        current = forward ? lh_ui_scene_next_depth_first(lh_ui_scene_get_root(self), current)
                          : lh_ui_scene_previous_depth_first(lh_ui_scene_get_root(self), current);
        if (current == lh_null)
        {
            current = forward ? lh_ui_scene_get_root(self)
                              : lh_ui_scene_previous_depth_first(lh_ui_scene_get_root(self),
                                                                 lh_ui_scene_get_root(self));
        }
    } while (current != start);

    lh_ui_scene_change_focused(self, lh_null);
    return lh_bool_false;
}

void
lh_ui_scene_paint_region(const lh_ui_scene_t *self, lh_ui_painter_t *painter,
                         const lh_math_rect_t *viewport, const lh_math_rect_t *region)
{
    const lh_ui_object_t *root = lh_ui_scene_get_root(self);
    const lh_ui_object_t *object = root;
    lh_ui_scene_paint_clip_t parents[LH_UI_SCENE_PAINT_CLIP_DEPTH];
    lh_usize_t depth = 0;
    lh_math_rect_t clipped_region;

    lh_ui_painter_set_opacity(painter, 255);
    if (viewport != region)
    {
        if (!lh_math_rect_try_get_intersection(viewport, region, &clipped_region))
        {
            lh_ui_painter_set_opacity(painter, 255);
            return;
        }
        region = &clipped_region;
    }

    while (object != lh_null)
    {
        const lh_ui_object_t *next = lh_null;
        if (lh_ui_object_is_visible(object))
        {
            lh_math_rect_t bounds, clip, child_clip, local_visual;
            lh_bool_t fast_clip = lh_bool_false;
            lh_bool_t visible = lh_bool_false;
            lh_bool_t paint_visible = lh_bool_false;
            lh_u8_t outset_top, outset_right, outset_bottom, outset_left;
            lh_u8_t opacity;
            lh_u8_t parent_opacity;

            lh_ui_object_get_paint_outsets(object, &outset_top, &outset_right, &outset_bottom,
                                           &outset_left);
            lh_ui_object_get_paint_bounds(object, &local_visual);

            if (depth == 0 || (depth <= LH_UI_SCENE_PAINT_CLIP_DEPTH &&
                               lh_ui_scene_paint_clip_is_valid(lh_addr_of(parents[depth - 1]))))
            {
                const lh_math_rect_t *local = lh_ui_object_get_bounds(object);
                const lh_math_rect_t *parent_clip = region;
                lh_s16_t x = lh_math_rect_get_x(local);
                lh_s16_t y = lh_math_rect_get_y(local);

                /* Adding two small coordinates fits in 16 bits. The absolute
                   origins then stay in an interval where their differences fit too. */
                if (LH_UI_SCENE_PAINT_CLIP_ORIGIN_FITS(x) && LH_UI_SCENE_PAINT_CLIP_ORIGIN_FITS(y))
                {
                    if (depth != 0)
                    {
                        x += lh_ui_scene_paint_clip_get_origin_x(lh_addr_of(parents[depth - 1]));
                        y += lh_ui_scene_paint_clip_get_origin_y(lh_addr_of(parents[depth - 1]));
                        parent_clip =
                            lh_ui_scene_paint_clip_get_clip(lh_addr_of(parents[depth - 1]));
                    }
                    lh_math_rect_init(&bounds, (lh_s16_t)x, (lh_s16_t)y, lh_math_rect_get_width(local),
                                   lh_math_rect_get_height(local));
                    visible = lh_math_rect_try_get_intersection(&bounds, parent_clip, &child_clip);
                    if ((outset_top | outset_right | outset_bottom | outset_left) == 0)
                    {
                        paint_visible = visible;
                        if (visible)
                        {
                            clip = child_clip;
                        }
                    }
                    else
                    {
                        lh_s32_t visual_x = (lh_s32_t)x + lh_math_rect_get_x(&local_visual);
                        lh_s32_t visual_y = (lh_s32_t)y + lh_math_rect_get_y(&local_visual);
                        if (lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX,
                                                              visual_x) &&
                            lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, visual_y))
                        {
                            lh_math_rect_t visual;
                            lh_math_rect_init(&visual, (lh_s16_t)visual_x, (lh_s16_t)visual_y,
                                           lh_math_rect_get_width(&local_visual),
                                           lh_math_rect_get_height(&local_visual));
                            paint_visible = lh_math_rect_try_get_intersection(&visual, parent_clip, &clip);
                        }
                    }
                    fast_clip = lh_bool_true;
                }
            }
            if (!fast_clip)
            {
                visible = lh_ui_scene_try_get_clip(self, object, region, &bounds, &child_clip);
                if ((outset_top | outset_right | outset_bottom | outset_left) == 0)
                {
                    paint_visible = visible;
                    if (visible)
                    {
                        clip = child_clip;
                    }
                }
                else
                {
                    paint_visible = lh_ui_scene_try_get_visual_clip(self, object, region,
                                                                    &local_visual, &bounds, &clip);
                }
            }
            if (visible || paint_visible)
            {
                parent_opacity =
                    depth == 0 ? 255
                    : depth <= LH_UI_SCENE_PAINT_CLIP_DEPTH
                        ? lh_ui_scene_paint_clip_get_opacity(lh_addr_of(parents[depth - 1]))
                        : lh_ui_scene_get_ancestor_opacity(lh_ui_object_get_parent(object));
                opacity = lh_ui_scene_get_composite_opacity(object, parent_opacity);
                const lh_ui_object_class_t *class = lh_ui_object_get_class(object);
                if (paint_visible && class != lh_null)
                {
                    lh_ui_painter_set_opacity(painter, opacity);
                    lh_ui_painter_set_clip(painter, &clip);
                    lh_ui_object_paint_cb paint = lh_ui_object_class_get_paint(class);
                    if (paint != lh_null)
                    {
                        lh_ui_scene_invoke_paint(self, paint, object, painter, &bounds,
                                                 object == lh_ui_scene_get_focused(self));
                    }
                }
                next = visible ? lh_ui_object_get_first_child(object) : lh_null;
                if (next != lh_null)
                {
                    if (depth < LH_UI_SCENE_PAINT_CLIP_DEPTH)
                    {
                        lh_s16_t x = lh_ui_object_get_children_offset_x(object);
                        lh_s16_t y = lh_ui_object_get_children_offset_y(object);
                        lh_ui_scene_paint_clip_set_valid(lh_addr_of(parents[depth]), lh_bool_false);
                        lh_ui_scene_paint_clip_set_opacity(lh_addr_of(parents[depth]), opacity);
                        if (fast_clip && LH_UI_SCENE_PAINT_CLIP_ORIGIN_FITS(x) &&
                            LH_UI_SCENE_PAINT_CLIP_ORIGIN_FITS(y))
                        {
                            x += lh_math_rect_get_x(&bounds);
                            y += lh_math_rect_get_y(&bounds);
                            if (LH_UI_SCENE_PAINT_CLIP_ORIGIN_FITS(x) &&
                                LH_UI_SCENE_PAINT_CLIP_ORIGIN_FITS(y))
                            {
                                lh_ui_scene_paint_clip_set_clip(lh_addr_of(parents[depth]),
                                                                child_clip);
                                lh_ui_scene_paint_clip_set_origin_x(lh_addr_of(parents[depth]), x);
                                lh_ui_scene_paint_clip_set_origin_y(lh_addr_of(parents[depth]), y);
                                lh_ui_scene_paint_clip_set_valid(lh_addr_of(parents[depth]),
                                                                 lh_bool_true);
                            }
                        }
                    }
                    ++depth;
                    object = next;
                    continue;
                }
            }
        }

        for (; object != root; object = lh_ui_object_get_parent(object), --depth)
        {
            next = lh_ui_object_get_next_sibling(object);
            if (next != lh_null)
            {
                break;
            }
        }
        object = next;
    }
    lh_ui_painter_set_opacity(painter, 255);
}

lh_bool_t
lh_ui_scene_try_remove_child(lh_ui_scene_t *self, lh_ui_object_t *parent, lh_ui_object_t *child)
{
    lh_u8_t slot;

    if (parent == lh_null || child == lh_null || !lh_ui_scene_contains(self, parent) ||
        lh_ui_object_get_parent(child) != parent)
    {
        return lh_bool_false;
    }
    for (slot = 0; slot < LH_UI_SCENE_POINTER_CAPACITY; ++slot)
    {
        if (lh_ui_scene_get_pointer_active(self)[slot] &&
            (lh_ui_scene_is_in_subtree(child, lh_ui_scene_get_pointer_target(self)[slot]) ||
             lh_ui_scene_is_in_subtree(child, lh_ui_scene_get_pointer_capture(self)[slot])))
        {
            lh_ui_scene_try_pointer_event(self, lh_ui_scene_get_pointer_ids(self)[slot],
                                          LH_UI_POINTER_CANCEL, 0, 0);
        }
    }
    if (lh_ui_scene_get_focused(self) != lh_null &&
        lh_ui_scene_is_in_subtree(child, lh_ui_scene_get_focused(self)))
    {
        lh_ui_scene_change_focused(self, lh_null);
    }
    if (lh_ui_scene_get_focus_scope(self) != lh_null &&
        lh_ui_scene_is_in_subtree(child, lh_ui_scene_get_focus_scope(self)))
    {
        lh_ui_scene_try_set_focus_scope(self, lh_null);
    }
    if (lh_ui_scene_get_hovered(self) != lh_null &&
        lh_ui_scene_is_in_subtree(child, lh_ui_scene_get_hovered(self)))
    {
        lh_ui_object_set_hovered(lh_ui_scene_get_hovered_mut(self), lh_bool_false);
        lh_ui_scene_set_hovered(self, lh_null);
        lh_ui_scene_set_has_hovered_pointer(self, lh_bool_false);
    }
    return lh_ui_object_try_remove_child(parent, child);
}

lh_bool_t
lh_ui_scene_try_focus_next(lh_ui_scene_t *self)
{
    return lh_ui_scene_try_traverse_focus(self, lh_bool_true);
}

lh_bool_t
lh_ui_scene_try_focus_previous(lh_ui_scene_t *self)
{
    return lh_ui_scene_try_traverse_focus(self, lh_bool_false);
}

void
lh_ui_scene_paint(const lh_ui_scene_t *self, lh_ui_painter_t *painter, const lh_math_rect_t *viewport)
{
    lh_ui_scene_paint_region(self, painter, viewport, viewport);
}

void
lh_ui_scene_paint_damage(const lh_ui_scene_t *self, lh_ui_painter_t *painter,
                         const lh_math_rect_t *viewport, const lh_ui_damage_t *damage)
{
    /* Keep a complete tree replay per region: a painter may quantize pixel
       clips to coarser output cells, making cross-region reordering visible. */
    for (lh_u8_t index = 0; index < lh_ui_damage_get_size(damage); ++index)
    {
        lh_ui_scene_paint_region(self, painter, viewport,
                                 lh_ui_damage_get_rectangle(damage, index));
    }
}

lh_bool_t
lh_ui_scene_try_focus_direction(lh_ui_scene_t *self, lh_ui_scene_direction_t direction)
{
    const lh_ui_object_t *focused = lh_ui_scene_get_focused(self);
    const lh_ui_object_t *candidate;
    const lh_ui_object_t *root = lh_ui_scene_get_root(self);
    lh_math_rect_t viewport, source_bounds, candidate_bounds, candidate_clip;
    lh_s32_t source_x, source_y, candidate_x, candidate_y, delta_x, delta_y;
    lh_u32_t primary, secondary, score, best_score = 0xFFFFFFFFu;
    const lh_ui_object_t *best = lh_null;

    if (direction < LH_UI_SCENE_DIRECTION_UP || direction > LH_UI_SCENE_DIRECTION_RIGHT)
    {
        return lh_bool_false;
    }
    if (lh_ui_scene_try_move_focus(self,
                                   direction == LH_UI_SCENE_DIRECTION_UP     ? LH_UI_INPUT_UP
                                   : direction == LH_UI_SCENE_DIRECTION_DOWN ? LH_UI_INPUT_DOWN
                                   : direction == LH_UI_SCENE_DIRECTION_LEFT ? LH_UI_INPUT_LEFT
                                                                             : LH_UI_INPUT_RIGHT))
    {
        return lh_bool_true;
    }
    if (focused == lh_null || !lh_ui_scene_is_eligible(self, focused))
    {
        return lh_ui_scene_try_focus_next(self);
    }
    if (!lh_ui_scene_try_get_absolute_bounds(self, root, &viewport) ||
        !lh_ui_scene_try_get_absolute_bounds(self, focused, &source_bounds))
    {
        return lh_bool_false;
    }

    source_x = (lh_s32_t)lh_math_rect_get_x(&source_bounds) +
               (lh_s32_t)lh_math_rect_get_width(&source_bounds) / 2;
    source_y = (lh_s32_t)lh_math_rect_get_y(&source_bounds) +
               (lh_s32_t)lh_math_rect_get_height(&source_bounds) / 2;
    for (candidate = root; candidate != lh_null;
         candidate = lh_ui_scene_next_depth_first(root, candidate))
    {
        if (candidate == focused || !lh_ui_scene_is_eligible(self, candidate) ||
            !lh_ui_scene_try_get_absolute_bounds(self, candidate, &candidate_bounds))
        {
            continue;
        }
        if (!lh_ui_scene_try_get_clip(self, candidate, &viewport, &candidate_bounds,
                                      &candidate_clip) &&
            !lh_ui_scene_is_revealable(self, candidate))
        {
            continue;
        }
        candidate_x = (lh_s32_t)lh_math_rect_get_x(&candidate_bounds) +
                      (lh_s32_t)lh_math_rect_get_width(&candidate_bounds) / 2;
        candidate_y = (lh_s32_t)lh_math_rect_get_y(&candidate_bounds) +
                      (lh_s32_t)lh_math_rect_get_height(&candidate_bounds) / 2;
        delta_x = candidate_x - source_x;
        delta_y = candidate_y - source_y;
        if (direction == LH_UI_SCENE_DIRECTION_RIGHT && delta_x <= 0)
        {
            continue;
        }
        if (direction == LH_UI_SCENE_DIRECTION_LEFT && delta_x >= 0)
        {
            continue;
        }
        if (direction == LH_UI_SCENE_DIRECTION_DOWN && delta_y <= 0)
        {
            continue;
        }
        if (direction == LH_UI_SCENE_DIRECTION_UP && delta_y >= 0)
        {
            continue;
        }
        if (direction == LH_UI_SCENE_DIRECTION_LEFT || direction == LH_UI_SCENE_DIRECTION_RIGHT)
        {
            primary = (lh_u32_t)(delta_x < 0 ? -delta_x : delta_x);
            secondary = (lh_u32_t)(delta_y < 0 ? -delta_y : delta_y);
        }
        else
        {
            primary = (lh_u32_t)(delta_y < 0 ? -delta_y : delta_y);
            secondary = (lh_u32_t)(delta_x < 0 ? -delta_x : delta_x);
        }
        score = primary + secondary * 2u;
        if (score < best_score)
        {
            best_score = score;
            best = candidate;
        }
    }
    if (best == lh_null)
    {
        return lh_bool_false;
    }
    return lh_ui_scene_try_set_focus(self, (lh_ui_object_t *)best);
}
