/**
 * @file object.h
 * @brief ::lh_ui_object_t — the common state and tree link of a UI object.
 *
 * Widgets embed this type as their first member and add their own data. The
 * object does not allocate, free, or own widget memory. Bounds are relative to
 * the parent; sibling order defines drawing order.
 */

#ifndef LH_UI_OBJECT_H
#define LH_UI_OBJECT_H

#include <lh/ui/object/class.h>
#include <lh/ui/object/fields.h>
#include <lh/ui/object/flag.h>
#include <lh/ui/style.h>
#include <lh/ui/damage.h>
#include <lh/ui/layout/constraints.h>

/** @brief Common state embedded by UI widgets. Fields are accessed below. */
typedef struct lh_ui_object lh_ui_object_t;

struct lh_ui_object
{
    lh_ui_object_fields(lh_ui_rect_t, struct lh_ui_object *, const lh_ui_object_class_t *,
                        const lh_ui_style_t *, const lh_ui_layout_constraints_t *, lh_u8_t,
                        lh_u16_t, lh_u16_t, lh_ui_damage_t *, lh_u16_t, lh_s16_t, lh_u8_t, lh_u8_t);
};

/** @brief Sentinel returned when this object does not expose a text baseline. */
#define LH_UI_OBJECT_NO_BASELINE 65535u

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Local bounds relative to the parent. @param self Not ::lh_null. */
const lh_ui_rect_t *
lh_ui_object_get_bounds(const lh_ui_object_t *self);

/** @brief Assigned width before layout; @param self Not ::lh_null. */
lh_u16_t
lh_ui_object_get_preferred_width(const lh_ui_object_t *self);

/** @brief Assigned height before layout; @param self Not ::lh_null. */
lh_u16_t
lh_ui_object_get_preferred_height(const lh_ui_object_t *self);

/** @brief Baseline offset from the object's top, or LH_UI_OBJECT_NO_BASELINE. */
lh_u16_t
lh_ui_object_get_baseline(const lh_ui_object_t *self);

/** @brief Main-axis growth weight used by a linear layout; @param self Not ::lh_null. */
lh_u8_t
lh_ui_object_get_layout_grow(const lh_ui_object_t *self);

/** @brief Optional borrowed size constraints, or ::lh_null. */
const lh_ui_layout_constraints_t *
lh_ui_object_get_layout_constraints(const lh_ui_object_t *self);

/** @brief X translation applied to children by the single-axis content offset. */
lh_s16_t
lh_ui_object_get_children_offset_x(const lh_ui_object_t *self);

/** @brief Y translation applied to children by the single-axis content offset. */
lh_s16_t
lh_ui_object_get_children_offset_y(const lh_ui_object_t *self);

/** @brief Set a single-axis translation for the content of this container. */
void
lh_ui_object_set_children_offset(lh_ui_object_t *self, lh_s16_t offset, lh_bool_t horizontal);

/** @brief Read paint overflow margins in top, right, bottom, left order. */
void
lh_ui_object_get_paint_outsets(const lh_ui_object_t *self, lh_u8_t *top, lh_u8_t *right,
                               lh_u8_t *bottom, lh_u8_t *left);
/** @brief Set paint overflow margins; damage covers both old and new visual bounds. */
void
lh_ui_object_set_paint_outsets(lh_ui_object_t *self, lh_u8_t top, lh_u8_t right, lh_u8_t bottom,
                               lh_u8_t left);
/** @brief Get the local visual bounds expanded by the object's paint outsets. */
void
lh_ui_object_get_paint_bounds(const lh_ui_object_t *self, lh_ui_rect_t *bounds);

/** @brief Synchronize this object's paint outsets with its style's flat shadow. */
void
lh_ui_object_set_style_shadow_enabled(lh_ui_object_t *self, lh_bool_t enabled);

/** @brief Parent object, or ::lh_null for a root/detached object. @param self Not ::lh_null. */
const lh_ui_object_t *
lh_ui_object_get_parent(const lh_ui_object_t *self);

/** @brief First child in insertion order, or ::lh_null. @param self Not ::lh_null. */
const lh_ui_object_t *
lh_ui_object_get_first_child(const lh_ui_object_t *self);

/** @brief Next sibling in insertion order, or ::lh_null. @param self Not ::lh_null. */
const lh_ui_object_t *
lh_ui_object_get_next_sibling(const lh_ui_object_t *self);

/** @brief Whether the object is visible and not collapsed. @param self Not ::lh_null. */
lh_bool_t
lh_ui_object_is_visible(const lh_ui_object_t *self);

/** @brief Whether the object is enabled. @param self Not ::lh_null. */
lh_bool_t
lh_ui_object_is_enabled(const lh_ui_object_t *self);

/** @brief Whether the object can receive focus. @param self Not ::lh_null. */
lh_bool_t
lh_ui_object_is_focusable(const lh_ui_object_t *self);

/** @brief Whether the object and its subtree are collapsed. @param self Not ::lh_null. */
lh_bool_t
lh_ui_object_is_collapsed(const lh_ui_object_t *self);

/** @brief Whether the scene currently reports a pointer over this object. @param self Not
 * ::lh_null. */
lh_bool_t
lh_ui_object_is_hovered(const lh_ui_object_t *self);

/** @brief Set pointer hover state; scenes normally manage this automatically. */
void
lh_ui_object_set_hovered(lh_ui_object_t *self, lh_bool_t hovered);

/** @brief Whether at least one pointer is pressing this object. @param self Not ::lh_null. */
lh_bool_t
lh_ui_object_is_pressed(const lh_ui_object_t *self);

/** @brief Set pointer press state; scenes normally manage this automatically. */
void
lh_ui_object_set_pressed(lh_ui_object_t *self, lh_bool_t pressed);

/** @brief Paint behavior shared by instances of this widget type, or ::lh_null. */
const lh_ui_object_class_t *
lh_ui_object_get_class(const lh_ui_object_t *self);

/** @brief Effective local or scene-theme style, or ::lh_null when none is assigned. */
const lh_ui_style_t *
lh_ui_object_get_style(const lh_ui_object_t *self);

/** @brief Resolve disabled, pressed, focused, hover, then normal paint state. */
lh_ui_style_state_t
lh_ui_object_get_style_state(const lh_ui_object_t *self, lh_bool_t focused);

/**
 * @brief The damage journal of the tree the object belongs to.
 *
 * The journal belongs to the root of the tree. The caller owns it and keeps it
 * alive while the object stays attached to a tree.
 *
 * @param self Not ::lh_null.
 * @return The journal of the root object, or ::lh_null when none is bound.
 */
lh_ui_damage_t *
lh_ui_object_get_tree_damage(const lh_ui_object_t *self);

/**
 * @brief Initialize an object that is detached and has no children.
 *
 * Reinitializing a linked object would leave its old parent's link invalid.
 * Bounds are copied; visible and enabled default to true, focusable to false.
 */
void
lh_ui_object_init(lh_ui_object_t *self, const lh_ui_rect_t *bounds);

/** @brief Change the local bounds. @param self Not ::lh_null. */
void
lh_ui_object_set_bounds(lh_ui_object_t *self, const lh_ui_rect_t *bounds);

/** @brief Set the preferred size used by layout; run scene layout afterwards. */
void
lh_ui_object_set_preferred_size(lh_ui_object_t *self, lh_u16_t width, lh_u16_t height);

/**
 * @brief Set a baseline offset for row layouts, or clear it with the sentinel.
 * Rows without a baseline use their bottom edge as the fallback.
 */
void
lh_ui_object_set_baseline(lh_ui_object_t *self, lh_u16_t baseline);

/** @brief Set a layout-computed rectangle without changing preferred size. */
void
lh_ui_object_set_layout_bounds(lh_ui_object_t *self, const lh_ui_rect_t *bounds);

/** @brief Set the linear-layout main-axis growth weight; zero keeps preferred size. */
void
lh_ui_object_set_layout_grow(lh_ui_object_t *self, lh_u8_t weight);

/**
 * @brief Bind immutable caller-owned constraints; ::lh_null restores defaults.
 * Run ::lh_ui_scene_layout after changing the constraints binding.
 */
void
lh_ui_object_set_layout_constraints(lh_ui_object_t *self,
                                    const lh_ui_layout_constraints_t *constraints);
/** @brief Bind shared immutable widget behavior; @p class remains caller-owned. */
void
lh_ui_object_set_class(lh_ui_object_t *self, const lh_ui_object_class_t *object_class);

/** @brief Bind a local shared style override; ::lh_null returns to the scene theme. */
void
lh_ui_object_set_style(lh_ui_object_t *self, const lh_ui_style_t *style);

/** @brief Set the scene-resolved style unless a local non-null style overrides it. */
void
lh_ui_object_set_theme_style(lh_ui_object_t *self, const lh_ui_style_t *style);

/** @brief Set visibility. @param self Not ::lh_null. */
void
lh_ui_object_set_visible(lh_ui_object_t *self, lh_bool_t visible);

/** @brief Set enabled state. @param self Not ::lh_null. */
void
lh_ui_object_set_enabled(lh_ui_object_t *self, lh_bool_t enabled);

/** @brief Set whether this object may receive focus. @param self Not ::lh_null. */
void
lh_ui_object_set_focusable(lh_ui_object_t *self, lh_bool_t focusable);

/**
 * @brief Collapse or expand this subtree.
 *
 * A collapsed object and its descendants are not laid out, painted, hit-tested,
 * or eligible for focus. Run the scene layout after changing this flag.
 */
void
lh_ui_object_set_collapsed(lh_ui_object_t *self, lh_bool_t collapsed);

/**
 * @brief Set or clear one flag of the object.
 *
 * The object is invalidated when the flag changed.
 *
 * @param self    Not ::lh_null.
 * @param flag    The flag to change.
 * @param enabled ::lh_bool_true sets the flag, ::lh_bool_false clears it.
 */
void
lh_ui_object_set_flag(lh_ui_object_t *self, lh_ui_object_flag_t flag, lh_bool_t enabled);

/** @brief Mark the object's visible bounds dirty in its attached scene journal. */
void
lh_ui_object_invalidate(const lh_ui_object_t *self);

/** @brief Mark this object and its ancestors for a layout pass. @param self Not ::lh_null. */
void
lh_ui_object_invalidate_layout(lh_ui_object_t *self);

/** @brief Whether this tree node has a pending layout pass; null is clean. */
lh_bool_t
lh_ui_object_is_layout_dirty(const lh_ui_object_t *self);

/** @brief Clear this node's layout flag; normally used by scene layout. */
void
lh_ui_object_clear_layout_dirty(lh_ui_object_t *self);

/** @brief Bind the scene damage journal on a detached/root object. */
void
lh_ui_object_set_damage(lh_ui_object_t *self, lh_ui_damage_t *damage);

/** @brief Refresh the observed style revision and invalidate when it changed. */
void
lh_ui_object_sync_style(lh_ui_object_t *self);

/**
 * @brief Append a detached object as the last child.
 *
 * A child already in a tree is rejected; detach it first. Adding an ancestor
 * below its descendant is rejected to prevent cycles. Later siblings are
 * later in drawing order.
 *
 * @return ::lh_bool_true when attached; ::lh_bool_false when this would create a cycle
 *         or the child is already attached.
 */
lh_bool_t
lh_ui_object_try_add_child(lh_ui_object_t *self, lh_ui_object_t *child);

/**
 * @brief Detach @p child if it is a direct child of @p self.
 *
 * Use ::lh_ui_scene_try_remove_child when @p self belongs to an active scene;
 * this lower-level tree operation does not clear scene focus or pointer refs.
 *
 * @param self  Not ::lh_null.
 * @param child Not ::lh_null.
 * @return ::lh_bool_true when the child was detached; ::lh_bool_false when @p child is not
 *         a direct child of @p self.
 */
lh_bool_t
lh_ui_object_try_remove_child(lh_ui_object_t *self, lh_ui_object_t *child);

/**
 * @brief Move an attached object to the end of its siblings (frontmost draw order).
 *
 * @param self Not ::lh_null.
 * @return ::lh_bool_true when the order changed; ::lh_bool_false when the object has no
 *         parent or already is the last sibling.
 */
lh_bool_t
lh_ui_object_try_bring_to_front(lh_ui_object_t *self);

/**
 * @brief Move an attached object to the beginning of its siblings (backmost draw order).
 *
 * @param self Not ::lh_null.
 * @return ::lh_bool_true when the order changed; ::lh_bool_false when the object has no
 *         parent or already is the first sibling.
 */
lh_bool_t
lh_ui_object_try_send_to_back(lh_ui_object_t *self);

/**
 * @brief Record @p local_bounds, moved by (@p origin_x, @p origin_y), in @p damage;
 *        nothing when the result falls outside the 16-bit coordinate range.
 * @param damage       The journal.
 * @param local_bounds Bounds relative to the origin.
 * @param origin_x     Absolute column of the origin.
 * @param origin_y     Absolute row of the origin.
 */
void
lh_ui_object_mark_local_paint_bounds(lh_ui_damage_t *damage, const lh_ui_rect_t *local_bounds,
                                     lh_s32_t origin_x, lh_s32_t origin_y);

/**
 * @brief Bring the cached shadow insets of @p self up to date with its style: the
 *        paint bounds then reach as far as the style's shadow does.
 * @param self Not ::lh_null.
 */
void
lh_ui_object_update_style_shadow(lh_ui_object_t *self);

/**
 * @brief Store @p bounds as the local bounds of @p self, nothing else: no damage and
 *        no layout (the level-1 write ::lh_ui_object_set_bounds is built on).
 * @param self   Not ::lh_null.
 * @param bounds Copied.
 */
void
lh_ui_object_set_bounds_value(lh_ui_object_t *self, const lh_ui_rect_t *bounds);

LH_COMPILER_EXTERN_C_END

#endif
