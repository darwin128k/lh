/** @file object.c @brief Common UI object state and tree links. */

#include <lh/ui/code.h>

#include <lh/ui/object.h>
#if defined(LH_UI_CODE_BANKED)
#    include "object/region.h"
#endif

#define LH_UI_OBJECT_STATE_LAYOUT_DIRTY ((lh_u8_t)1u)
#define LH_UI_OBJECT_STATE_LOCAL_STYLE ((lh_u8_t)2u)

static void
lh_ui_object_set_bounds_value(lh_ui_object_t *self, const lh_ui_rect_t *bounds);

#if defined(LH_UI_CODE_BANKED)
#endif

lh_ui_damage_t *
lh_ui_object_get_tree_damage(const lh_ui_object_t *self)
{
    const lh_ui_object_t *root = self;
    while (lh_ui_object_get_parent(root) != lh_null)
    {
        root = lh_ui_object_get_parent(root);
    }
    return root->damage;
}

static void
lh_ui_object_mark_local_paint_bounds(lh_ui_damage_t *damage, const lh_ui_rect_t *local_bounds,
                                     lh_s32_t origin_x, lh_s32_t origin_y)
{
    lh_s32_t x = origin_x + lh_ui_rect_get_x(local_bounds);
    lh_s32_t y = origin_y + lh_ui_rect_get_y(local_bounds);
    lh_ui_rect_t absolute;

    if (x < -32768L || x > 32767L || y < -32768L || y > 32767L)
    {
        return;
    }
    lh_ui_rect_set(&absolute, (lh_s16_t)x, (lh_s16_t)y, lh_ui_rect_get_width(local_bounds),
                   lh_ui_rect_get_height(local_bounds));
    lh_ui_damage_mark(damage, &absolute);
}

void
lh_ui_object_get_paint_bounds(const lh_ui_object_t *self, lh_ui_rect_t *bounds)
{
    lh_u32_t width = (lh_u32_t)lh_ui_rect_get_width(&self->bounds) + self->paint_outset_left +
                     self->paint_outset_right;
    lh_u32_t height = (lh_u32_t)lh_ui_rect_get_height(&self->bounds) + self->paint_outset_top +
                      self->paint_outset_bottom;
    if (width > 65535u)
    {
        width = 65535u;
    }
    if (height > 65535u)
    {
        height = 65535u;
    }
    lh_ui_rect_set(bounds, -(lh_s16_t)self->paint_outset_left, -(lh_s16_t)self->paint_outset_top,
                   (lh_u16_t)width, (lh_u16_t)height);
}

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_1_NOINLINE
#endif
static void
lh_ui_object_invalidate_impl(const lh_ui_object_t *self)
{
    const lh_ui_object_t *current;
    lh_ui_damage_t *damage = lh_ui_object_get_tree_damage(self);
    lh_s32_t x = 0;
    lh_s32_t y = 0;
    const lh_ui_object_t *parent;
    lh_ui_rect_t bounds;

    if (damage == lh_null)
    {
        return;
    }
    current = self;
    while (current != lh_null)
    {
        const lh_ui_rect_t *local = lh_ui_object_get_bounds(current);
        x += lh_ui_rect_get_x(local);
        y += lh_ui_rect_get_y(local);
        parent = lh_ui_object_get_parent(current);
        if (parent == lh_null)
        {
            break;
        }
        x += lh_ui_object_get_children_offset_x(parent);
        y += lh_ui_object_get_children_offset_y(parent);
        current = parent;
    }
    if (x < -32768L || x > 32767L || y < -32768L || y > 32767L)
    {
        return;
    }
    lh_ui_object_get_paint_bounds(self, &bounds);
    lh_ui_object_mark_local_paint_bounds(damage, &bounds, x, y);
}

#if defined(LH_UI_CODE_BANKED)
/* Mainline-only scratch for the cold invalidation overlay. Interrupt handlers
   must not enter UI invalidation; the target adapter restores its prior code
   region before returning. */
static const lh_ui_object_t *lh_ui_object_invalidate_target;

LH_UI_CODE_BANK_1_NOINLINE
static void
lh_ui_object_invalidate_banked(void)
{
    lh_ui_object_invalidate_impl(lh_ui_object_invalidate_target);
}

/* UI work already running from bank 1 must not nest the mapper trampoline. */
LH_UI_CODE_BANK_1_NOINLINE void
lh_ui_object_invalidate_region_1(const lh_ui_object_t *self)
{
    lh_ui_object_invalidate_impl(self);
}

/* Linear layout's bank-2 worker cannot enter the bank-1 invalidation trampoline.
   Keep this narrow copy beside the worker that needs it. */
static void
lh_ui_object_invalidate_layout_change(const lh_ui_object_t *self)
{
    const lh_ui_object_t *current;
    lh_ui_damage_t *damage = lh_ui_object_get_tree_damage(self);
    lh_s32_t x = 0;
    lh_s32_t y = 0;
    const lh_ui_object_t *parent;
    lh_ui_rect_t bounds;

    if (damage == lh_null)
    {
        return;
    }
    current = self;
    while (current != lh_null)
    {
        const lh_ui_rect_t *local = lh_ui_object_get_bounds(current);
        x += lh_ui_rect_get_x(local);
        y += lh_ui_rect_get_y(local);
        parent = lh_ui_object_get_parent(current);
        if (parent == lh_null)
        {
            break;
        }
        x += lh_ui_object_get_children_offset_x(parent);
        y += lh_ui_object_get_children_offset_y(parent);
        current = parent;
    }
    if (x < -32768L || x > 32767L || y < -32768L || y > 32767L)
    {
        return;
    }
    lh_ui_object_get_paint_bounds(self, &bounds);
    lh_ui_object_mark_local_paint_bounds(damage, &bounds, x, y);
}

LH_UI_CODE_BANK_2_NOINLINE void
lh_ui_object_set_layout_bounds_region_2(lh_ui_object_t *self, const lh_ui_rect_t *bounds)
{
    if (lh_ui_rect_get_x(lh_ui_object_get_bounds(self)) == lh_ui_rect_get_x(bounds) &&
        lh_ui_rect_get_y(lh_ui_object_get_bounds(self)) == lh_ui_rect_get_y(bounds) &&
        lh_ui_rect_get_width(lh_ui_object_get_bounds(self)) == lh_ui_rect_get_width(bounds) &&
        lh_ui_rect_get_height(lh_ui_object_get_bounds(self)) == lh_ui_rect_get_height(bounds))
    {
        return;
    }
    lh_ui_object_invalidate_layout_change(self);
    lh_ui_object_set_bounds_value(self, bounds);
    lh_ui_object_invalidate_layout_change(self);
}
#endif

void
lh_ui_object_invalidate(const lh_ui_object_t *self)
{
#if defined(LH_UI_CODE_BANKED)
    lh_ui_object_invalidate_target = self;
    LH_UI_CALL_CODE_BANK(1, lh_ui_object_invalidate_banked);
#else
    lh_ui_object_invalidate_impl(self);
#endif
}

void
lh_ui_object_invalidate_layout(lh_ui_object_t *self)
{
    lh_ui_object_t *current;
    for (current = self; current != lh_null;
         current = (lh_ui_object_t *)lh_ui_object_get_parent(current))
    {
        current->state |= LH_UI_OBJECT_STATE_LAYOUT_DIRTY;
    }
}

lh_bool_t
lh_ui_object_is_layout_dirty(const lh_ui_object_t *self)
{
    return self != lh_null && (self->state & LH_UI_OBJECT_STATE_LAYOUT_DIRTY) != 0;
}

void
lh_ui_object_clear_layout_dirty(lh_ui_object_t *self)
{
    self->state &= (lh_u8_t)~LH_UI_OBJECT_STATE_LAYOUT_DIRTY;
}

void
lh_ui_object_set_damage(lh_ui_object_t *self, lh_ui_damage_t *damage)
{
    self->damage = damage;
    lh_ui_object_invalidate(self);
}

const lh_ui_rect_t *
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

lh_s16_t
lh_ui_object_get_children_offset_x(const lh_ui_object_t *self)
{
    return (self->flags & LH_UI_OBJECT_CHILD_OFFSET_HORIZONTAL) != 0 ? self->children_offset : 0;
}

lh_s16_t
lh_ui_object_get_children_offset_y(const lh_ui_object_t *self)
{
    return (self->flags & LH_UI_OBJECT_CHILD_OFFSET_HORIZONTAL) != 0 ? 0 : self->children_offset;
}

void
lh_ui_object_set_children_offset(lh_ui_object_t *self, lh_s16_t offset, lh_bool_t horizontal)
{
    lh_u8_t previous_flags = self->flags;
    lh_s16_t previous_offset = self->children_offset;
    if (horizontal)
    {
        self->flags |= LH_UI_OBJECT_CHILD_OFFSET_HORIZONTAL;
    }
    else
    {
        self->flags &= (lh_u8_t)~LH_UI_OBJECT_CHILD_OFFSET_HORIZONTAL;
    }
    if (previous_offset == offset && previous_flags == self->flags)
    {
        return;
    }
    self->children_offset = offset;
    /* The node bounds do not change, so its current area covers the old and
       new positions of all clipped descendants. */
    lh_ui_object_invalidate(self);
}

void
lh_ui_object_get_paint_outsets(const lh_ui_object_t *self, lh_u8_t *top, lh_u8_t *right,
                               lh_u8_t *bottom, lh_u8_t *left)
{
    if (top != lh_null)
    {
        *top = self->paint_outset_top;
    }
    if (right != lh_null)
    {
        *right = self->paint_outset_right;
    }
    if (bottom != lh_null)
    {
        *bottom = self->paint_outset_bottom;
    }
    if (left != lh_null)
    {
        *left = self->paint_outset_left;
    }
}

void
lh_ui_object_set_paint_outsets(lh_ui_object_t *self, lh_u8_t top, lh_u8_t right, lh_u8_t bottom,
                               lh_u8_t left)
{
    if (self->paint_outset_top == top && self->paint_outset_right == right &&
        self->paint_outset_bottom == bottom && self->paint_outset_left == left)
    {
        return;
    }
    lh_ui_object_invalidate(self);
    self->paint_outset_top = top;
    self->paint_outset_right = right;
    self->paint_outset_bottom = bottom;
    self->paint_outset_left = left;
    lh_ui_object_invalidate(self);
}

static void
lh_ui_object_update_style_shadow(lh_ui_object_t *self)
{
    lh_s8_t x = 0, y = 0;
    lh_u32_t rgba = 0;
    lh_u8_t top, right, bottom, left;

    if ((self->flags & LH_UI_OBJECT_STYLE_SHADOW) == 0)
    {
        return;
    }
    if (self->style != lh_null)
    {
        lh_ui_style_get_shadow(self->style, &x, &y, &rgba);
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
lh_ui_object_set_style_shadow_enabled(lh_ui_object_t *self, lh_bool_t enabled)
{
    lh_bool_t was_enabled = (lh_bool_t)((self->flags & LH_UI_OBJECT_STYLE_SHADOW) != 0);
    if (was_enabled == enabled)
    {
        return;
    }
    if (enabled)
    {
        self->flags |= LH_UI_OBJECT_STYLE_SHADOW;
    }
    else
    {
        self->flags &= (lh_u8_t)~LH_UI_OBJECT_STYLE_SHADOW;
    }
    lh_ui_object_update_style_shadow(self);
    if (!enabled)
    {
        lh_ui_object_set_paint_outsets(self, 0, 0, 0, 0);
    }
}

const lh_ui_object_t *
lh_ui_object_get_parent(const lh_ui_object_t *self)
{
    return self->parent;
}

const lh_ui_object_t *
lh_ui_object_get_first_child(const lh_ui_object_t *self)
{
    return self->first_child;
}

const lh_ui_object_t *
lh_ui_object_get_next_sibling(const lh_ui_object_t *self)
{
    return self->next_sibling;
}

lh_bool_t
lh_ui_object_is_visible(const lh_ui_object_t *self)
{
    return (lh_bool_t)((self->flags & (LH_UI_OBJECT_VISIBLE | LH_UI_OBJECT_COLLAPSED)) ==
                       LH_UI_OBJECT_VISIBLE);
}

lh_bool_t
lh_ui_object_is_enabled(const lh_ui_object_t *self)
{
    return (lh_bool_t)((self->flags & LH_UI_OBJECT_ENABLED) != 0);
}

lh_bool_t
lh_ui_object_is_focusable(const lh_ui_object_t *self)
{
    return (lh_bool_t)((self->flags & LH_UI_OBJECT_FOCUSABLE) != 0);
}

lh_bool_t
lh_ui_object_is_collapsed(const lh_ui_object_t *self)
{
    return (lh_bool_t)((self->flags & LH_UI_OBJECT_COLLAPSED) != 0);
}

lh_bool_t
lh_ui_object_is_hovered(const lh_ui_object_t *self)
{
    return (lh_bool_t)((self->flags & LH_UI_OBJECT_HOVERED) != 0);
}

void
lh_ui_object_set_hovered(lh_ui_object_t *self, lh_bool_t hovered)
{
    lh_ui_object_set_flag(self, LH_UI_OBJECT_HOVERED, hovered);
}

lh_bool_t
lh_ui_object_is_pressed(const lh_ui_object_t *self)
{
    return (lh_bool_t)((self->flags & LH_UI_OBJECT_PRESSED) != 0);
}

void
lh_ui_object_set_pressed(lh_ui_object_t *self, lh_bool_t pressed)
{
    lh_ui_object_set_flag(self, LH_UI_OBJECT_PRESSED, pressed);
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
lh_ui_object_init(lh_ui_object_t *self, const lh_ui_rect_t *bounds)
{
    self->parent = lh_null;
    self->damage = lh_null;
    self->paint_outset_top = 0;
    self->paint_outset_right = 0;
    self->paint_outset_bottom = 0;
    self->paint_outset_left = 0;
    self->baseline = LH_UI_OBJECT_NO_BASELINE;
    lh_ui_object_set_bounds(self, bounds);
    self->first_child = lh_null;
    self->next_sibling = lh_null;
    self->object_class = lh_null;
    self->style = lh_null;
    self->layout_constraints = lh_null;
    self->flags = LH_UI_OBJECT_VISIBLE | LH_UI_OBJECT_ENABLED;
    self->state = LH_UI_OBJECT_STATE_LAYOUT_DIRTY;
    self->layout_grow = 0;
    self->style_revision = 0;
    self->children_offset = 0;
}

void
lh_ui_object_set_bounds(lh_ui_object_t *self, const lh_ui_rect_t *bounds)
{
    lh_ui_object_set_layout_bounds(self, bounds);
    self->preferred_width = lh_ui_rect_get_width(bounds);
    self->preferred_height = lh_ui_rect_get_height(bounds);
    lh_ui_object_invalidate_layout(self);
}

void
lh_ui_object_set_preferred_size(lh_ui_object_t *self, lh_u16_t width, lh_u16_t height)
{
    if (self->preferred_width == width && self->preferred_height == height)
    {
        return;
    }
    self->preferred_width = width;
    self->preferred_height = height;
    lh_ui_object_invalidate_layout(self);
    lh_ui_object_invalidate(self);
}

void
lh_ui_object_set_baseline(lh_ui_object_t *self, lh_u16_t baseline)
{
    if (self->baseline == baseline)
    {
        return;
    }
    self->baseline = baseline;
    lh_ui_object_invalidate_layout(self);
}

void
lh_ui_object_set_layout_bounds(lh_ui_object_t *self, const lh_ui_rect_t *bounds)
{
    if (lh_ui_rect_get_x(&self->bounds) == lh_ui_rect_get_x(bounds) &&
        lh_ui_rect_get_y(&self->bounds) == lh_ui_rect_get_y(bounds) &&
        lh_ui_rect_get_width(&self->bounds) == lh_ui_rect_get_width(bounds) &&
        lh_ui_rect_get_height(&self->bounds) == lh_ui_rect_get_height(bounds))
    {
        return;
    }
    lh_ui_object_invalidate(self);
    lh_ui_object_set_bounds_value(self, bounds);
    lh_ui_object_invalidate(self);
}

static void
lh_ui_object_set_bounds_value(lh_ui_object_t *self, const lh_ui_rect_t *bounds)
{
    lh_ui_rect_set(&self->bounds, lh_ui_rect_get_x(bounds), lh_ui_rect_get_y(bounds),
                   lh_ui_rect_get_width(bounds), lh_ui_rect_get_height(bounds));
}

void
lh_ui_object_set_layout_grow(lh_ui_object_t *self, lh_u8_t weight)
{
    if (self->layout_grow == weight)
    {
        return;
    }
    self->layout_grow = weight;
    lh_ui_object_invalidate_layout(self);
}

void
lh_ui_object_set_layout_constraints(lh_ui_object_t *self,
                                    const lh_ui_layout_constraints_t *constraints)
{
    if (self->layout_constraints == constraints)
    {
        return;
    }
    lh_ui_object_invalidate_layout(self);
    lh_ui_object_invalidate(self);
    self->layout_constraints = constraints;
    lh_ui_object_invalidate(self);
}

void
lh_ui_object_set_class(lh_ui_object_t *self, const lh_ui_object_class_t *object_class)
{
    if (self->object_class == object_class)
    {
        return;
    }
    lh_ui_object_invalidate_layout(self);
    lh_ui_object_invalidate(self);
    self->object_class = object_class;
    lh_ui_object_invalidate(self);
}

void
lh_ui_object_set_style(lh_ui_object_t *self, const lh_ui_style_t *style)
{
    if (style != lh_null)
    {
        self->state |= LH_UI_OBJECT_STATE_LOCAL_STYLE;
    }
    else
    {
        self->state &= (lh_u8_t)~LH_UI_OBJECT_STATE_LOCAL_STYLE;
    }
    if (self->style == style)
    {
        return;
    }
    lh_ui_object_invalidate_layout(self);
    lh_ui_object_invalidate(self);
    self->style = style;
    self->style_revision = style == lh_null ? 0 : lh_ui_style_get_revision(style);
    lh_ui_object_update_style_shadow(self);
    lh_ui_object_invalidate(self);
}

void
lh_ui_object_set_theme_style(lh_ui_object_t *self, const lh_ui_style_t *style)
{
    if ((self->state & LH_UI_OBJECT_STATE_LOCAL_STYLE) != 0 || self->style == style)
    {
        return;
    }
    lh_ui_object_invalidate_layout(self);
    lh_ui_object_invalidate(self);
    self->style = style;
    self->style_revision = style == lh_null ? 0 : lh_ui_style_get_revision(style);
    lh_ui_object_update_style_shadow(self);
    lh_ui_object_invalidate(self);
}

void
lh_ui_object_sync_style(lh_ui_object_t *self)
{
    lh_u16_t revision;
    if (self->style == lh_null)
    {
        return;
    }
    revision = lh_ui_style_get_revision(self->style);
    if (self->style_revision == revision)
    {
        return;
    }
    lh_ui_object_invalidate_layout(self);
    lh_ui_object_update_style_shadow(self);
    self->style_revision = revision;
    lh_ui_object_invalidate(self);
}

void
lh_ui_object_set_flag(lh_ui_object_t *self, lh_ui_object_flag_t flag, lh_bool_t enabled)
{
    lh_u8_t previous = self->flags;
    if (enabled)
    {
        self->flags = (lh_u8_t)(self->flags | flag);
    }
    else
    {
        self->flags = (lh_u8_t)(self->flags & (lh_u8_t)~flag);
    }
    if (previous != self->flags)
    {
        if ((flag & LH_UI_OBJECT_COLLAPSED) != 0)
        {
            lh_ui_object_invalidate_layout(self);
        }
        lh_ui_object_invalidate(self);
    }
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

lh_bool_t
lh_ui_object_try_add_child(lh_ui_object_t *self, lh_ui_object_t *child)
{
    lh_ui_object_t *ancestor;
    lh_ui_object_t **tail;

    if (child->parent != lh_null || child == self)
    {
        return lh_bool_false;
    }
    for (ancestor = self; ancestor != lh_null; ancestor = ancestor->parent)
    {
        if (ancestor == child)
        {
            return lh_bool_false;
        }
    }

    tail = &self->first_child;
    while (*tail != lh_null)
    {
        tail = &(*tail)->next_sibling;
    }
    *tail = child;
    child->parent = self;
    child->next_sibling = lh_null;
    lh_ui_object_invalidate_layout(self);
    lh_ui_object_invalidate(child);
    return lh_bool_true;
}

lh_bool_t
lh_ui_object_try_remove_child(lh_ui_object_t *self, lh_ui_object_t *child)
{
    lh_ui_object_t **link = &self->first_child;

    while (*link != lh_null && *link != child)
    {
        link = &(*link)->next_sibling;
    }
    if (*link == lh_null)
    {
        return lh_bool_false;
    }
    lh_ui_object_invalidate(child);
    *link = child->next_sibling;
    child->parent = lh_null;
    child->next_sibling = lh_null;
    lh_ui_object_invalidate_layout(self);
    return lh_bool_true;
}

lh_bool_t
lh_ui_object_try_bring_to_front(lh_ui_object_t *self)
{
    lh_ui_object_t *parent = self->parent;
    lh_ui_object_t **link;

    if (parent == lh_null)
    {
        return lh_bool_false;
    }
    link = &parent->first_child;
    while (*link != lh_null && *link != self)
    {
        link = &(*link)->next_sibling;
    }
    if (*link == lh_null)
    {
        return lh_bool_false;
    }
    if (self->next_sibling == lh_null)
    {
        return lh_bool_true;
    }
    lh_ui_object_invalidate(self);
    *link = self->next_sibling;
    self->next_sibling = lh_null;
    link = &parent->first_child;
    while (*link != lh_null)
    {
        link = &(*link)->next_sibling;
    }
    *link = self;
    lh_ui_object_invalidate_layout(parent);
    lh_ui_object_invalidate(self);
    return lh_bool_true;
}

lh_bool_t
lh_ui_object_try_send_to_back(lh_ui_object_t *self)
{
    lh_ui_object_t *parent = self->parent;
    lh_ui_object_t **link;

    if (parent == lh_null)
    {
        return lh_bool_false;
    }
    link = &parent->first_child;
    while (*link != lh_null && *link != self)
    {
        link = &(*link)->next_sibling;
    }
    if (*link == lh_null)
    {
        return lh_bool_false;
    }
    if (link == &parent->first_child)
    {
        return lh_bool_true;
    }
    lh_ui_object_invalidate(self);
    *link = self->next_sibling;
    self->next_sibling = parent->first_child;
    parent->first_child = self;
    lh_ui_object_invalidate_layout(parent);
    lh_ui_object_invalidate(self);
    return lh_bool_true;
}
