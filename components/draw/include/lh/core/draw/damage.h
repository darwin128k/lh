/**
 * @file damage.h
 * @brief Non-owning frame damage journal: ::lh_draw_damage_t.
 *
 * Collects damaged rectangles inside a frame's bounds without allocating
 * memory. Each added rectangle is clipped to the frame bounds; intersecting
 * rectangles merge; when the caller's buffer fills up or the damaged area
 * exceeds half of the frame, the journal collapses to a single rectangle
 * covering the whole frame.
 */

#ifndef LH_DRAW_DAMAGE_H
#define LH_DRAW_DAMAGE_H

#include <lh/core/draw/damage/fields.h>
#include <lh/core/math/rect.h>

/**
 * @struct lh_draw_damage
 * @brief Non-owning journal of damaged rectangles for one frame.
 */
struct lh_draw_damage
{
    /** Members: ::lh_draw_damage_fields. */
    lh_draw_damage_fields(lh_math_rect_t, lh_usize_t);
};

/** @copybrief lh_draw_damage */
typedef struct lh_draw_damage lh_draw_damage_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Non-owned array of damaged rectangles. */
const lh_math_rect_t *
lh_draw_damage_get_rects(const lh_draw_damage_t *self);

/** @brief Mutable non-owned array of damaged rectangles. */
lh_math_rect_t *
lh_draw_damage_get_rects_mut(lh_draw_damage_t *self);

/** @brief Store the non-owned array of damaged rectangles. */
lh_void
lh_draw_damage_set_rects(lh_draw_damage_t *self, lh_math_rect_t *rects);

/** @brief Maximum number of rectangles the journal can hold before collapsing. */
lh_usize_t
lh_draw_damage_get_capacity(const lh_draw_damage_t *self);

/** @brief Store the capacity of the rectangle array. */
lh_void
lh_draw_damage_set_capacity(lh_draw_damage_t *self, lh_usize_t capacity);

/** @brief Current number of damaged rectangles in the journal. */
lh_usize_t
lh_draw_damage_get_count(const lh_draw_damage_t *self);

/** @brief Store the current number of damaged rectangles. */
lh_void
lh_draw_damage_set_count(lh_draw_damage_t *self, lh_usize_t count);

/** @brief Frame bounds that clip all added rectangles. */
const lh_math_rect_t *
lh_draw_damage_get_bounds(const lh_draw_damage_t *self);

/** @brief Mutable frame bounds of @p self. */
lh_math_rect_t *
lh_draw_damage_get_bounds_mut(lh_draw_damage_t *self);

/** @brief Store the frame bounds of @p self. */
lh_void
lh_draw_damage_set_bounds(lh_draw_damage_t *self, const lh_math_rect_t *bounds);

/**
 * @brief Initialize @p self with caller storage @p rects of @p capacity and
 *        frame @p bounds; starts empty.
 */
lh_void
lh_draw_damage_init(lh_draw_damage_t *self, lh_math_rect_t *rects, lh_usize_t capacity,
                    const lh_math_rect_t *bounds);

/** @brief Reset the journal to empty (`count == 0`). */
lh_void
lh_draw_damage_clear(lh_draw_damage_t *self);

/** @brief True when no rectangles are recorded (`count == 0`). */
lh_bool_t
lh_draw_damage_is_empty(const lh_draw_damage_t *self);

/** @brief True when the journal holds a single rectangle equal to `bounds`. */
lh_bool_t
lh_draw_damage_is_full_frame(const lh_draw_damage_t *self);

/**
 * @brief Collapse the journal to the single full-frame `bounds` rectangle
 *        (when `capacity > 0` and `bounds` is non-empty).
 */
lh_void
lh_draw_damage_mark_full(lh_draw_damage_t *self);

/**
 * @brief Record @p rect in the journal.
 *
 * Clips @p rect to `bounds`, merges any intersecting rectangles already in
 * the journal, and collapses to full-frame when `capacity` is exhausted or
 * the combined damaged area exceeds half of `bounds`.
 */
lh_void
lh_draw_damage_add(lh_draw_damage_t *self, const lh_math_rect_t *rect);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_DAMAGE_H */
