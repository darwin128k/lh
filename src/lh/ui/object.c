/** @file object.c @brief Common UI object state and tree links. */

#include <lh/ui/object.h>

#include <lh/core/util/addr.h>
#include <lh/core/math.h>
#include <lh/core/util/interval.h>

#define LH_UI_OBJECT_STATE_LAYOUT_DIRTY ((lh_u8_t)1u)
#define LH_UI_OBJECT_STATE_LOCAL_STYLE ((lh_u8_t)2u)

void
lh_ui_object_mark_local_paint_bounds(lh_ui_damage_t *damage, const lh_math_rect_t *local_bounds,
                                     lh_s32_t origin_x, lh_s32_t origin_y)
{
    lh_s32_t x = origin_x + lh_math_rect_get_x(local_bounds);
    lh_s32_t y = origin_y + lh_math_rect_get_y(local_bounds);
    lh_math_rect_t absolute;

    if (!lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, x) ||
        !lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, y))
    {
        return;
    }
    lh_math_rect_init(&absolute, (lh_s16_t)x, (lh_s16_t)y, lh_math_rect_get_width(local_bounds),
                   lh_math_rect_get_height(local_bounds));
    lh_ui_damage_mark(damage, &absolute);
}

const lh_math_rect_t *
lh_ui_object_get_bounds(const lh_ui_object_t *self)
{
    return &self->bounds;
}

lh_u16_t
lh_ui_object_get_preferred_width(const lh_ui_object_t *self)
{
    return self->preferred_width;
}

lh_u16_t
lh_ui_object_get_preferred_height(const lh_ui_object_t *self)
{
    return self->preferred_height;
}

lh_u16_t
lh_ui_object_get_baseline(const lh_ui_object_t *self)
{
    return self->baseline;
}

lh_u8_t
lh_ui_object_get_layout_grow(const lh_ui_object_t *self)
{
    return self->layout_grow;
}

const lh_ui_layout_constraints_t *
lh_ui_object_get_layout_constraints(const lh_ui_object_t *self)
{
    return self->layout_constraints;
}

const lh_ui_object_t *
lh_ui_object_get_parent(const lh_ui_object_t *self)
{
    return self->parent;
}

lh_ui_object_t *
lh_ui_object_get_parent_mut(lh_ui_object_t *self)
{
    return self->parent;
}

const lh_ui_object_t *
lh_ui_object_get_first_child(const lh_ui_object_t *self)
{
    return self->first_child;
}

lh_ui_object_t *
lh_ui_object_get_first_child_mut(lh_ui_object_t *self)
{
    return self->first_child;
}

const lh_ui_object_t *
lh_ui_object_get_next_sibling(const lh_ui_object_t *self)
{
    return self->next_sibling;
}

lh_ui_object_t *
lh_ui_object_get_next_sibling_mut(lh_ui_object_t *self)
{
    return self->next_sibling;
}

const lh_ui_object_class_t *
lh_ui_object_get_class(const lh_ui_object_t *self)
{
    return self->object_class;
}

const lh_ui_style_t *
lh_ui_object_get_style(const lh_ui_object_t *self)
{
    return self->style;
}

lh_math_rect_t *
lh_ui_object_get_bounds_mut(lh_ui_object_t *self)
{
    return lh_addr_of(self->bounds);
}

void
lh_ui_object_set_parent(lh_ui_object_t *self, lh_ui_object_t *parent)
{
    self->parent = parent;
}

void
lh_ui_object_set_first_child(lh_ui_object_t *self, lh_ui_object_t *first_child)
{
    self->first_child = first_child;
}

void
lh_ui_object_set_next_sibling(lh_ui_object_t *self, lh_ui_object_t *next_sibling)
{
    self->next_sibling = next_sibling;
}

void
lh_ui_object_set_object_class(lh_ui_object_t *self, const lh_ui_object_class_t *object_class)
{
    self->object_class = object_class;
}

lh_u8_t
lh_ui_object_get_flags(const lh_ui_object_t *self)
{
    return self->flags;
}

void
lh_ui_object_set_flags(lh_ui_object_t *self, lh_u8_t flags)
{
    self->flags = flags;
}

lh_u8_t
lh_ui_object_get_state(const lh_ui_object_t *self)
{
    return self->state;
}

void
lh_ui_object_set_state(lh_ui_object_t *self, lh_u8_t state)
{
    self->state = state;
}

void
lh_ui_object_set_preferred_width(lh_ui_object_t *self, lh_u16_t preferred_width)
{
    self->preferred_width = preferred_width;
}

void
lh_ui_object_set_preferred_height(lh_ui_object_t *self, lh_u16_t preferred_height)
{
    self->preferred_height = preferred_height;
}

lh_ui_damage_t *
lh_ui_object_get_damage(const lh_ui_object_t *self)
{
    return self->damage;
}

lh_u16_t
lh_ui_object_get_style_revision(const lh_ui_object_t *self)
{
    return self->style_revision;
}

void
lh_ui_object_set_style_revision(lh_ui_object_t *self, lh_u16_t style_revision)
{
    self->style_revision = style_revision;
}

lh_s16_t
lh_ui_object_get_children_offset(const lh_ui_object_t *self)
{
    return self->children_offset;
}

lh_u8_t
lh_ui_object_get_paint_outset_top(const lh_ui_object_t *self)
{
    return self->paint_outset_top;
}

void
lh_ui_object_set_paint_outset_top(lh_ui_object_t *self, lh_u8_t paint_outset_top)
{
    self->paint_outset_top = paint_outset_top;
}

lh_u8_t
lh_ui_object_get_paint_outset_right(const lh_ui_object_t *self)
{
    return self->paint_outset_right;
}

void
lh_ui_object_set_paint_outset_right(lh_ui_object_t *self, lh_u8_t paint_outset_right)
{
    self->paint_outset_right = paint_outset_right;
}

lh_u8_t
lh_ui_object_get_paint_outset_bottom(const lh_ui_object_t *self)
{
    return self->paint_outset_bottom;
}

void
lh_ui_object_set_paint_outset_bottom(lh_ui_object_t *self, lh_u8_t paint_outset_bottom)
{
    self->paint_outset_bottom = paint_outset_bottom;
}

lh_u8_t
lh_ui_object_get_paint_outset_left(const lh_ui_object_t *self)
{
    return self->paint_outset_left;
}

void
lh_ui_object_set_paint_outset_left(lh_ui_object_t *self, lh_u8_t paint_outset_left)
{
    self->paint_outset_left = paint_outset_left;
}

void
lh_ui_object_set_style(lh_ui_object_t *self, const lh_ui_style_t *style)
{
    self->style = style;
}

void
lh_ui_object_set_layout_constraints(lh_ui_object_t *self,
                                    const lh_ui_layout_constraints_t *layout_constraints)
{
    self->layout_constraints = layout_constraints;
}

void
lh_ui_object_set_baseline(lh_ui_object_t *self, lh_u16_t baseline)
{
    self->baseline = baseline;
}

void
lh_ui_object_set_layout_grow(lh_ui_object_t *self, lh_u8_t layout_grow)
{
    self->layout_grow = layout_grow;
}

void
lh_ui_object_set_damage(lh_ui_object_t *self, lh_ui_damage_t *damage)
{
    self->damage = damage;
}

void
lh_ui_object_set_children_offset(lh_ui_object_t *self, lh_s16_t children_offset)
{
    self->children_offset = children_offset;
}

lh_ui_damage_t *
lh_ui_object_get_tree_damage(const lh_ui_object_t *self)
{
    const lh_ui_object_t *root = self;
    while (lh_ui_object_get_parent(root) != lh_null)
    {
        root = lh_ui_object_get_parent(root);
    }
    return lh_ui_object_get_damage(root);
}

void
lh_ui_object_get_paint_bounds(const lh_ui_object_t *self, lh_math_rect_t *bounds)
{
    lh_u32_t width = (lh_u32_t)lh_math_rect_get_width(lh_ui_object_get_bounds(self)) +
                     lh_ui_object_get_paint_outset_left(self) +
                     lh_ui_object_get_paint_outset_right(self);
    lh_u32_t height = (lh_u32_t)lh_math_rect_get_height(lh_ui_object_get_bounds(self)) +
                      lh_ui_object_get_paint_outset_top(self) +
                      lh_ui_object_get_paint_outset_bottom(self);
    width = lh_math_min(width, LH_U16_T_MAX);
    height = lh_math_min(height, LH_U16_T_MAX);
    lh_math_rect_init(bounds, -(lh_s16_t)lh_ui_object_get_paint_outset_left(self),
                   -(lh_s16_t)lh_ui_object_get_paint_outset_top(self), (lh_u16_t)width,
                   (lh_u16_t)height);
}

void
lh_ui_object_invalidate_layout(lh_ui_object_t *self)
{
    lh_ui_object_t *current;
    for (current = self; current != lh_null;
         current = (lh_ui_object_t *)lh_ui_object_get_parent(current))
    {
        lh_ui_object_set_state(current,
                               lh_ui_object_get_state(current) | (LH_UI_OBJECT_STATE_LAYOUT_DIRTY));
    }
}

lh_bool_t
lh_ui_object_is_layout_dirty(const lh_ui_object_t *self)
{
    return self != lh_null && (lh_ui_object_get_state(self) & LH_UI_OBJECT_STATE_LAYOUT_DIRTY) != 0;
}

void
lh_ui_object_clear_layout_dirty(lh_ui_object_t *self)
{
    lh_ui_object_set_state(self, lh_ui_object_get_state(self) &
                                     ((lh_u8_t)~LH_UI_OBJECT_STATE_LAYOUT_DIRTY));
}

lh_s16_t
lh_ui_object_get_children_offset_x(const lh_ui_object_t *self)
{
    return (lh_ui_object_get_flags(self) & LH_UI_OBJECT_CHILD_OFFSET_HORIZONTAL) != 0
               ? lh_ui_object_get_children_offset(self)
               : 0;
}

lh_s16_t
lh_ui_object_get_children_offset_y(const lh_ui_object_t *self)
{
    return (lh_ui_object_get_flags(self) & LH_UI_OBJECT_CHILD_OFFSET_HORIZONTAL) != 0
               ? 0
               : lh_ui_object_get_children_offset(self);
}

void
lh_ui_object_get_paint_outsets(const lh_ui_object_t *self, lh_u8_t *top, lh_u8_t *right,
                               lh_u8_t *bottom, lh_u8_t *left)
{
    if (top != lh_null)
    {
        *top = lh_ui_object_get_paint_outset_top(self);
    }
    if (right != lh_null)
    {
        *right = lh_ui_object_get_paint_outset_right(self);
    }
    if (bottom != lh_null)
    {
        *bottom = lh_ui_object_get_paint_outset_bottom(self);
    }
    if (left != lh_null)
    {
        *left = lh_ui_object_get_paint_outset_left(self);
    }
}

lh_bool_t
lh_ui_object_is_visible(const lh_ui_object_t *self)
{
    return (lh_bool_t)((lh_ui_object_get_flags(self) &
                        (LH_UI_OBJECT_VISIBLE | LH_UI_OBJECT_COLLAPSED)) == LH_UI_OBJECT_VISIBLE);
}

lh_bool_t
lh_ui_object_is_enabled(const lh_ui_object_t *self)
{
    return (lh_bool_t)((lh_ui_object_get_flags(self) & LH_UI_OBJECT_ENABLED) != 0);
}

lh_bool_t
lh_ui_object_is_focusable(const lh_ui_object_t *self)
{
    return (lh_bool_t)((lh_ui_object_get_flags(self) & LH_UI_OBJECT_FOCUSABLE) != 0);
}

lh_bool_t
lh_ui_object_is_collapsed(const lh_ui_object_t *self)
{
    return (lh_bool_t)((lh_ui_object_get_flags(self) & LH_UI_OBJECT_COLLAPSED) != 0);
}

lh_bool_t
lh_ui_object_is_style_shadow_enabled(const lh_ui_object_t *self)
{
    return (lh_bool_t)((lh_ui_object_get_flags(self) & LH_UI_OBJECT_STYLE_SHADOW) != 0);
}

lh_bool_t
lh_ui_object_is_hovered(const lh_ui_object_t *self)
{
    return (lh_bool_t)((lh_ui_object_get_flags(self) & LH_UI_OBJECT_HOVERED) != 0);
}

lh_bool_t
lh_ui_object_is_pressed(const lh_ui_object_t *self)
{
    return (lh_bool_t)((lh_ui_object_get_flags(self) & LH_UI_OBJECT_PRESSED) != 0);
}

void
lh_ui_object_set_bounds_value(lh_ui_object_t *self, const lh_math_rect_t *bounds)
{
    lh_math_rect_init(lh_ui_object_get_bounds_mut(self), lh_math_rect_get_x(bounds),
                   lh_math_rect_get_y(bounds), lh_math_rect_get_width(bounds),
                   lh_math_rect_get_height(bounds));
}

lh_ui_object_t *
lh_ui_object_get_last_child_mut(lh_ui_object_t *self)
{
    lh_ui_object_t *last = lh_null;

    for (lh_ui_object_t *child = lh_ui_object_get_first_child_mut(self); child != lh_null;
         child = lh_ui_object_get_next_sibling_mut(child))
    {
        last = child;
    }
    return last;
}

lh_bool_t
lh_ui_object_try_find_previous_child(lh_ui_object_t *self, const lh_ui_object_t *child,
                                     lh_ui_object_t **previous)
{
    lh_ui_object_t *before = lh_null;

    for (lh_ui_object_t *current = lh_ui_object_get_first_child_mut(self); current != lh_null;
         current = lh_ui_object_get_next_sibling_mut(current))
    {
        if (current == child)
        {
            *previous = before;
            return lh_bool_true;
        }
        before = current;
    }
    return lh_bool_false;
}

void
lh_ui_object_set_child_after(lh_ui_object_t *self, lh_ui_object_t *previous, lh_ui_object_t *child)
{
    if (previous == lh_null)
    {
        lh_ui_object_set_first_child(self, child);
    }
    else
    {
        lh_ui_object_set_next_sibling(previous, child);
    }
}

void
lh_ui_object_invalidate(const lh_ui_object_t *self)
{
    const lh_ui_object_t *current;
    lh_ui_damage_t *damage = lh_ui_object_get_tree_damage(self);
    lh_s32_t x = 0;
    lh_s32_t y = 0;
    const lh_ui_object_t *parent;
    lh_math_rect_t bounds;

    if (damage == lh_null)
    {
        return;
    }
    current = self;
    while (current != lh_null)
    {
        const lh_math_rect_t *local = lh_ui_object_get_bounds(current);
        x += lh_math_rect_get_x(local);
        y += lh_math_rect_get_y(local);
        parent = lh_ui_object_get_parent(current);
        if (parent == lh_null)
        {
            break;
        }
        x += lh_ui_object_get_children_offset_x(parent);
        y += lh_ui_object_get_children_offset_y(parent);
        current = parent;
    }
    if (!lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, x) ||
        !lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, y))
    {
        return;
    }
    lh_ui_object_get_paint_bounds(self, &bounds);
    lh_ui_object_mark_local_paint_bounds(damage, &bounds, x, y);
}

lh_ui_style_state_t
lh_ui_object_get_style_state(const lh_ui_object_t *self, lh_bool_t focused)
{
    if (!lh_ui_object_is_enabled(self))
    {
        return LH_UI_STYLE_STATE_DISABLED;
    }
    if (lh_ui_object_is_pressed(self))
    {
        return LH_UI_STYLE_STATE_PRESSED;
    }
    if (focused)
    {
        return LH_UI_STYLE_STATE_FOCUSED;
    }
    if (lh_ui_object_is_hovered(self))
    {
        return LH_UI_STYLE_STATE_HOVERED;
    }
    return LH_UI_STYLE_STATE_NORMAL;
}

void
lh_ui_object_change_baseline(lh_ui_object_t *self, lh_u16_t baseline)
{
    if (lh_ui_object_get_baseline(self) == baseline)
    {
        return;
    }
    lh_ui_object_set_baseline(self, baseline);
    lh_ui_object_invalidate_layout(self);
}

void
lh_ui_object_change_layout_grow(lh_ui_object_t *self, lh_u8_t weight)
{
    if (lh_ui_object_get_layout_grow(self) == weight)
    {
        return;
    }
    lh_ui_object_set_layout_grow(self, weight);
    lh_ui_object_invalidate_layout(self);
}

void
lh_ui_object_change_damage(lh_ui_object_t *self, lh_ui_damage_t *damage)
{
    lh_ui_object_set_damage(self, damage);
    lh_ui_object_invalidate(self);
}

void
lh_ui_object_change_children_offset(lh_ui_object_t *self, lh_s16_t offset, lh_bool_t horizontal)
{
    lh_u8_t previous_flags = lh_ui_object_get_flags(self);
    lh_s16_t previous_offset = lh_ui_object_get_children_offset(self);
    if (horizontal)
    {
        lh_ui_object_set_flags(self, lh_ui_object_get_flags(self) |
                                         (LH_UI_OBJECT_CHILD_OFFSET_HORIZONTAL));
    }
    else
    {
        lh_ui_object_set_flags(self, lh_ui_object_get_flags(self) &
                                         ((lh_u8_t)~LH_UI_OBJECT_CHILD_OFFSET_HORIZONTAL));
    }
    if (previous_offset == offset && previous_flags == lh_ui_object_get_flags(self))
    {
        return;
    }
    lh_ui_object_set_children_offset(self, offset);
    /* The node bounds do not change, so its current area covers the old and
       new positions of all clipped descendants. */
    lh_ui_object_invalidate(self);
}

void
lh_ui_object_set_paint_outsets(lh_ui_object_t *self, lh_u8_t top, lh_u8_t right, lh_u8_t bottom,
                               lh_u8_t left)
{
    if (lh_ui_object_get_paint_outset_top(self) == top &&
        lh_ui_object_get_paint_outset_right(self) == right &&
        lh_ui_object_get_paint_outset_bottom(self) == bottom &&
        lh_ui_object_get_paint_outset_left(self) == left)
    {
        return;
    }
    lh_ui_object_invalidate(self);
    lh_ui_object_set_paint_outset_top(self, top);
    lh_ui_object_set_paint_outset_right(self, right);
    lh_ui_object_set_paint_outset_bottom(self, bottom);
    lh_ui_object_set_paint_outset_left(self, left);
    lh_ui_object_invalidate(self);
}

void
lh_ui_object_set_preferred_size(lh_ui_object_t *self, lh_u16_t width, lh_u16_t height)
{
    if (lh_ui_object_get_preferred_width(self) == width &&
        lh_ui_object_get_preferred_height(self) == height)
    {
        return;
    }
    lh_ui_object_set_preferred_width(self, width);
    lh_ui_object_set_preferred_height(self, height);
    lh_ui_object_invalidate_layout(self);
    lh_ui_object_invalidate(self);
}

void
lh_ui_object_set_layout_bounds(lh_ui_object_t *self, const lh_math_rect_t *bounds)
{
    if (lh_math_rect_get_x(lh_ui_object_get_bounds_mut(self)) == lh_math_rect_get_x(bounds) &&
        lh_math_rect_get_y(lh_ui_object_get_bounds_mut(self)) == lh_math_rect_get_y(bounds) &&
        lh_math_rect_get_width(lh_ui_object_get_bounds_mut(self)) == lh_math_rect_get_width(bounds) &&
        lh_math_rect_get_height(lh_ui_object_get_bounds_mut(self)) == lh_math_rect_get_height(bounds))
    {
        return;
    }
    lh_ui_object_invalidate(self);
    lh_ui_object_set_bounds_value(self, bounds);
    lh_ui_object_invalidate(self);
}

void
lh_ui_object_change_layout_constraints(lh_ui_object_t *self,
                                       const lh_ui_layout_constraints_t *constraints)
{
    if (lh_ui_object_get_layout_constraints(self) == constraints)
    {
        return;
    }
    lh_ui_object_invalidate_layout(self);
    lh_ui_object_invalidate(self);
    lh_ui_object_set_layout_constraints(self, constraints);
    lh_ui_object_invalidate(self);
}

void
lh_ui_object_set_class(lh_ui_object_t *self, const lh_ui_object_class_t *object_class)
{
    if (lh_ui_object_get_class(self) == object_class)
    {
        return;
    }
    lh_ui_object_invalidate_layout(self);
    lh_ui_object_invalidate(self);
    lh_ui_object_set_object_class(self, object_class);
    lh_ui_object_invalidate(self);
}

void
lh_ui_object_set_flag(lh_ui_object_t *self, lh_ui_object_flag_t flag, lh_bool_t enabled)
{
    lh_u8_t previous = lh_ui_object_get_flags(self);
    if (enabled)
    {
        lh_ui_object_set_flags(self, (lh_u8_t)(lh_ui_object_get_flags(self) | flag));
    }
    else
    {
        lh_ui_object_set_flags(self, (lh_u8_t)(lh_ui_object_get_flags(self) & (lh_u8_t)~flag));
    }
    if (previous != lh_ui_object_get_flags(self))
    {
        if ((flag & LH_UI_OBJECT_COLLAPSED) != 0)
        {
            lh_ui_object_invalidate_layout(self);
        }
        lh_ui_object_invalidate(self);
    }
}

lh_bool_t
lh_ui_object_try_add_child(lh_ui_object_t *self, lh_ui_object_t *child)
{
    if (lh_ui_object_get_parent(child) != lh_null || child == self)
    {
        return lh_bool_false;
    }
    for (const lh_ui_object_t *ancestor = self; ancestor != lh_null;
         ancestor = lh_ui_object_get_parent(ancestor))
    {
        if (ancestor == child)
        {
            return lh_bool_false;
        }
    }

    lh_ui_object_set_child_after(self, lh_ui_object_get_last_child_mut(self), child);
    lh_ui_object_set_parent(child, self);
    lh_ui_object_set_next_sibling(child, lh_null);
    lh_ui_object_invalidate_layout(self);
    lh_ui_object_invalidate(child);
    return lh_bool_true;
}

lh_bool_t
lh_ui_object_try_remove_child(lh_ui_object_t *self, lh_ui_object_t *child)
{
    lh_ui_object_t *previous;

    if (!lh_ui_object_try_find_previous_child(self, child, &previous))
    {
        return lh_bool_false;
    }
    lh_ui_object_invalidate(child);
    lh_ui_object_set_child_after(self, previous, lh_ui_object_get_next_sibling_mut(child));
    lh_ui_object_set_parent(child, lh_null);
    lh_ui_object_set_next_sibling(child, lh_null);
    lh_ui_object_invalidate_layout(self);
    return lh_bool_true;
}

lh_bool_t
lh_ui_object_try_bring_to_front(lh_ui_object_t *self)
{
    lh_ui_object_t *parent = lh_ui_object_get_parent_mut(self);
    lh_ui_object_t *previous;

    if (parent == lh_null || !lh_ui_object_try_find_previous_child(parent, self, &previous))
    {
        return lh_bool_false;
    }
    if (lh_ui_object_get_next_sibling(self) == lh_null)
    {
        return lh_bool_true;
    }
    lh_ui_object_invalidate(self);
    lh_ui_object_set_child_after(parent, previous, lh_ui_object_get_next_sibling_mut(self));
    lh_ui_object_set_next_sibling(self, lh_null);
    lh_ui_object_set_child_after(parent, lh_ui_object_get_last_child_mut(parent), self);
    lh_ui_object_invalidate_layout(parent);
    lh_ui_object_invalidate(self);
    return lh_bool_true;
}

lh_bool_t
lh_ui_object_try_send_to_back(lh_ui_object_t *self)
{
    lh_ui_object_t *parent = lh_ui_object_get_parent_mut(self);
    lh_ui_object_t *previous;

    if (parent == lh_null || !lh_ui_object_try_find_previous_child(parent, self, &previous))
    {
        return lh_bool_false;
    }
    if (previous == lh_null)
    {
        return lh_bool_true;
    }
    lh_ui_object_invalidate(self);
    lh_ui_object_set_child_after(parent, previous, lh_ui_object_get_next_sibling_mut(self));
    lh_ui_object_set_next_sibling(self, lh_ui_object_get_first_child_mut(parent));
    lh_ui_object_set_first_child(parent, self);
    lh_ui_object_invalidate_layout(parent);
    lh_ui_object_invalidate(self);
    return lh_bool_true;
}

void
lh_ui_object_update_style_shadow(lh_ui_object_t *self)
{
    lh_s8_t x = 0, y = 0;
    lh_u32_t rgba = 0;
    lh_u8_t top, right, bottom, left;

    if ((lh_ui_object_get_flags(self) & LH_UI_OBJECT_STYLE_SHADOW) == 0)
    {
        return;
    }
    if (lh_ui_object_get_style(self) != lh_null)
    {
        lh_ui_style_get_shadow(lh_ui_object_get_style(self), &x, &y, &rgba);
    }
    if ((rgba & 0xFFu) == 0)
    {
        x = y = 0;
    }
    left = x < 0 ? (lh_u8_t)-x : 0;
    right = x > 0 ? (lh_u8_t)x : 0;
    top = y < 0 ? (lh_u8_t)-y : 0;
    bottom = y > 0 ? (lh_u8_t)y : 0;
    lh_ui_object_set_paint_outsets(self, top, right, bottom, left);
}

void
lh_ui_object_set_hovered(lh_ui_object_t *self, lh_bool_t hovered)
{
    lh_ui_object_set_flag(self, LH_UI_OBJECT_HOVERED, hovered);
}

void
lh_ui_object_set_pressed(lh_ui_object_t *self, lh_bool_t pressed)
{
    lh_ui_object_set_flag(self, LH_UI_OBJECT_PRESSED, pressed);
}

void
lh_ui_object_set_bounds(lh_ui_object_t *self, const lh_math_rect_t *bounds)
{
    lh_ui_object_set_layout_bounds(self, bounds);
    lh_ui_object_set_preferred_width(self, lh_math_rect_get_width(bounds));
    lh_ui_object_set_preferred_height(self, lh_math_rect_get_height(bounds));
    lh_ui_object_invalidate_layout(self);
}

void
lh_ui_object_set_visible(lh_ui_object_t *self, lh_bool_t visible)
{
    lh_ui_object_set_flag(self, LH_UI_OBJECT_VISIBLE, visible);
}

void
lh_ui_object_set_enabled(lh_ui_object_t *self, lh_bool_t enabled)
{
    lh_ui_object_set_flag(self, LH_UI_OBJECT_ENABLED, enabled);
}

void
lh_ui_object_set_focusable(lh_ui_object_t *self, lh_bool_t focusable)
{
    lh_ui_object_set_flag(self, LH_UI_OBJECT_FOCUSABLE, focusable);
}

void
lh_ui_object_set_collapsed(lh_ui_object_t *self, lh_bool_t collapsed)
{
    lh_ui_object_set_flag(self, LH_UI_OBJECT_COLLAPSED, collapsed);
}

void
lh_ui_object_set_style_shadow_enabled(lh_ui_object_t *self, lh_bool_t enabled)
{
    lh_bool_t was_enabled =
        (lh_bool_t)((lh_ui_object_get_flags(self) & LH_UI_OBJECT_STYLE_SHADOW) != 0);
    if (was_enabled == enabled)
    {
        return;
    }
    if (enabled)
    {
        lh_ui_object_set_flags(self, lh_ui_object_get_flags(self) | (LH_UI_OBJECT_STYLE_SHADOW));
    }
    else
    {
        lh_ui_object_set_flags(self, lh_ui_object_get_flags(self) &
                                         ((lh_u8_t)~LH_UI_OBJECT_STYLE_SHADOW));
    }
    lh_ui_object_update_style_shadow(self);
    if (!enabled)
    {
        lh_ui_object_set_paint_outsets(self, 0, 0, 0, 0);
    }
}

void
lh_ui_object_init(lh_ui_object_t *self, const lh_math_rect_t *bounds)
{
    lh_ui_object_set_parent(self, lh_null);
    lh_ui_object_set_damage(self, lh_null);
    lh_ui_object_set_paint_outset_top(self, 0);
    lh_ui_object_set_paint_outset_right(self, 0);
    lh_ui_object_set_paint_outset_bottom(self, 0);
    lh_ui_object_set_paint_outset_left(self, 0);
    lh_ui_object_set_baseline(self, LH_UI_OBJECT_NO_BASELINE);
    lh_ui_object_set_bounds(self, bounds);
    lh_ui_object_set_first_child(self, lh_null);
    lh_ui_object_set_next_sibling(self, lh_null);
    lh_ui_object_set_object_class(self, lh_null);
    lh_ui_object_set_style(self, lh_null);
    lh_ui_object_set_layout_constraints(self, lh_null);
    lh_ui_object_set_flags(self, LH_UI_OBJECT_VISIBLE | LH_UI_OBJECT_ENABLED);
    lh_ui_object_set_state(self, LH_UI_OBJECT_STATE_LAYOUT_DIRTY);
    lh_ui_object_set_layout_grow(self, 0);
    lh_ui_object_set_style_revision(self, 0);
    lh_ui_object_set_children_offset(self, 0);
}

void
lh_ui_object_change_style(lh_ui_object_t *self, const lh_ui_style_t *style)
{
    if (style != lh_null)
    {
        lh_ui_object_set_state(self,
                               lh_ui_object_get_state(self) | (LH_UI_OBJECT_STATE_LOCAL_STYLE));
    }
    else
    {
        lh_ui_object_set_state(self, lh_ui_object_get_state(self) &
                                         ((lh_u8_t)~LH_UI_OBJECT_STATE_LOCAL_STYLE));
    }
    if (lh_ui_object_get_style(self) == style)
    {
        return;
    }
    lh_ui_object_invalidate_layout(self);
    lh_ui_object_invalidate(self);
    lh_ui_object_set_style(self, style);
    lh_ui_object_set_style_revision(self,
                                    style == lh_null ? 0 : lh_ui_style_resolve_revision(style));
    lh_ui_object_update_style_shadow(self);
    lh_ui_object_invalidate(self);
}

void
lh_ui_object_set_theme_style(lh_ui_object_t *self, const lh_ui_style_t *style)
{
    if ((lh_ui_object_get_state(self) & LH_UI_OBJECT_STATE_LOCAL_STYLE) != 0 ||
        lh_ui_object_get_style(self) == style)
    {
        return;
    }
    lh_ui_object_invalidate_layout(self);
    lh_ui_object_invalidate(self);
    lh_ui_object_set_style(self, style);
    lh_ui_object_set_style_revision(self,
                                    style == lh_null ? 0 : lh_ui_style_resolve_revision(style));
    lh_ui_object_update_style_shadow(self);
    lh_ui_object_invalidate(self);
}

void
lh_ui_object_sync_style(lh_ui_object_t *self)
{
    lh_u16_t revision;
    if (lh_ui_object_get_style(self) == lh_null)
    {
        return;
    }
    revision = lh_ui_style_resolve_revision(lh_ui_object_get_style(self));
    if (lh_ui_object_get_style_revision(self) == revision)
    {
        return;
    }
    lh_ui_object_invalidate_layout(self);
    lh_ui_object_update_style_shadow(self);
    lh_ui_object_set_style_revision(self, revision);
    lh_ui_object_invalidate(self);
}
