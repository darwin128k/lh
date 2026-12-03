/**
 * @file damage.h
 * @brief ::lh_ui_damage_t — bounded pixel-space dirty rectangles.
 *
 * The journal owns no memory. The caller provides its rectangle array, so the
 * same UI can run without an allocator on an 8-bit target or use a larger
 * journal on a desktop. When the array fills, all damage is conservatively
 * collapsed to one bounding rectangle.
 *
 * Level-one storage accessors expose unchecked state for composition; they do
 * not enforce `size <= capacity`. Callers should normally use the journal
 * operations rather than changing storage directly.
 */

#ifndef LH_UI_DAMAGE_H
#define LH_UI_DAMAGE_H

#include <lh/core/math/rect.h>
#include <lh/ui/damage/fields.h>

/** @brief The damage journal. Fields are accessed through the functions below. */
typedef struct lh_ui_damage
{
    lh_ui_damage_fields(lh_math_rect_t *, lh_math_rect_t, lh_u8_t, lh_u8_t);
} lh_ui_damage_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Number of retained dirty rectangles. @param self Not ::lh_null. */
lh_u8_t
lh_ui_damage_get_size(const lh_ui_damage_t *self);

/** @brief Store the number of retained dirty rectangles. */
void
lh_ui_damage_set_size(lh_ui_damage_t *self, lh_u8_t size);

/** @brief Clipping bounds copied at initialization. @param self Not ::lh_null. */
const lh_math_rect_t *
lh_ui_damage_get_bounds(const lh_ui_damage_t *self);

/** @brief Caller-owned rectangle storage. */
const lh_math_rect_t *
lh_ui_damage_get_rectangles(const lh_ui_damage_t *self);

/** @brief Mutable caller-owned rectangle storage. */
lh_math_rect_t *
lh_ui_damage_get_rectangles_mut(lh_ui_damage_t *self);

/** @brief Store caller-owned rectangle storage. */
void
lh_ui_damage_set_rectangles(lh_ui_damage_t *self, lh_math_rect_t *rectangles);

/** @brief Maximum number of retained rectangles. */
lh_u8_t
lh_ui_damage_get_capacity(const lh_ui_damage_t *self);

/** @brief Store the rectangle capacity. */
void
lh_ui_damage_set_capacity(lh_ui_damage_t *self, lh_u8_t capacity);

/**
 * @brief Whether two rectangles overlap or touch.
 *
 * The rectangles are compared as they are; an empty rectangle touches nothing.
 *
 * @param a Not ::lh_null.
 * @param b Not ::lh_null.
 * @return ::lh_bool_true when the rectangles overlap or share an edge.
 */
lh_bool_t
lh_ui_damage_touches(const lh_math_rect_t *a, const lh_math_rect_t *b);

/** @brief The bounds of the damage, to change in place. @param self Not ::lh_null. */
lh_math_rect_t *
lh_ui_damage_get_bounds_mut(lh_ui_damage_t *self);

/** @brief Copy clipping bounds into the journal. */
void
lh_ui_damage_set_bounds(lh_ui_damage_t *self, const lh_math_rect_t *bounds);

/** @brief Rectangle at @p index or ::lh_null when outside the journal. */
const lh_math_rect_t *
lh_ui_damage_get_rectangle(const lh_ui_damage_t *self, lh_u8_t index);

/** @brief Mutable storage slot; @p index must be below the configured capacity. */
lh_math_rect_t *
lh_ui_damage_get_storage_rectangle_mut(lh_ui_damage_t *self, lh_u8_t index);

/** @brief Whether the journal is empty. @param self Not ::lh_null. */
lh_bool_t
lh_ui_damage_is_empty(const lh_ui_damage_t *self);

/** @brief Forget all dirty regions. @param self Not ::lh_null. */
void
lh_ui_damage_clear(lh_ui_damage_t *self);

/** @brief Forget one processed region; later entries may move to its slot. */
void
lh_ui_damage_clear_rectangle(lh_ui_damage_t *self, lh_u8_t index);

/** @brief Clip and record damage; touching regions are coalesced. @param self Not ::lh_null. */
void
lh_ui_damage_mark(lh_ui_damage_t *self, const lh_math_rect_t *rectangle);

/**
 * @brief Initialize an empty journal clipped to @p bounds.
 * @param self Not ::lh_null.
 * @param rectangles Caller-owned array of @p capacity rectangles; may be null only when capacity is
 * 0.
 * @param capacity Number of rectangles the journal can retain (0..255).
 * @param bounds Pixel-space output bounds; copied.
 */
void
lh_ui_damage_init(lh_ui_damage_t *self, lh_math_rect_t *rectangles, lh_u8_t capacity,
                  const lh_math_rect_t *bounds);

LH_COMPILER_EXTERN_C_END

#endif
