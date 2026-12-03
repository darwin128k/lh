/**
 * @file size.h
 * @brief A 2D size of the integer line: ::lh_math_size_t is ::lh_math_point_t.
 *
 * Integer geometry is one chain: ::lh_math_scalar_t → ::lh_math_point_t (two
 * scalars) → ::lh_math_size_t (the same two scalars, read as `width` and
 * `height`) → ::lh_math_rect_t (an origin point and a size). A size is not a
 * struct of its own: it is the point type under a second name, so a size and
 * a point are the same bytes, and every operation a size shares with a point
 * is the point's, called through a name that says width and height.
 *
 * `width` is the point's `x`, `height` its `y`. The size adds only what a
 * point does not have: ::lh_math_size_from_extent, ::lh_math_size_is_empty,
 * ::lh_math_size_min_side and ::lh_math_size_inset.
 *
 * Negative extents are valid bit patterns but ::lh_math_size_is_empty treats
 * zero or negative extent as empty — used to represent "nothing" without a
 * sentinel (shared with ::lh_math_rect_is_empty).
 *
 * The fractional line is built the same way: ::lh_math_fsize_t is
 * ::lh_math_fpoint_t.
 */

#ifndef LH_MATH_SIZE_H
#define LH_MATH_SIZE_H

#include <lh/core/math/point.h>

/**
 * @typedef lh_math_size_t
 * @brief A 2D size: the point type, `x` read as width and `y` as height.
 */
typedef struct lh_math_point lh_math_size_t;

LH_COMPILER_EXTERN_C_BEGIN

/* -- init ------------------------------------------------------------------ */

/**
 * @brief Fill @p self from explicit extents (::lh_math_point_init).
 */
lh_void
lh_math_size_init(lh_math_size_t *self, lh_math_scalar_t width, lh_math_scalar_t height);

/**
 * @brief Fill @p self with the empty size `(0, 0)` (::lh_math_point_init_empty).
 */
lh_void
lh_math_size_init_empty(lh_math_size_t *self);

/* -- Accessors ------------------------------------------------------------- */

/**
 * @brief Width of @p self: the point's `x` (::lh_math_point_get_x).
 */
lh_math_scalar_t
lh_math_size_get_width(const lh_math_size_t *self);

/**
 * @brief Height of @p self: the point's `y` (::lh_math_point_get_y).
 */
lh_math_scalar_t
lh_math_size_get_height(const lh_math_size_t *self);

/**
 * @brief Set the width of @p self (::lh_math_point_set_x).
 */
lh_void
lh_math_size_set_width(lh_math_size_t *self, lh_math_scalar_t width);

/**
 * @brief Set the height of @p self (::lh_math_point_set_y).
 */
lh_void
lh_math_size_set_height(lh_math_size_t *self, lh_math_scalar_t height);

/**
 * @brief Size spanning from @p min (inclusive) to @p max (exclusive):
 *        `max - min` on each axis.
 */
lh_void
lh_math_size_from_extent(const lh_math_point_t *min, const lh_math_point_t *max,
                         lh_math_size_t *out);

/* -- Queries --------------------------------------------------------------- */

/**
 * @brief Element-wise equality (::lh_math_point_eq).
 */
lh_bool_t
lh_math_size_eq(const lh_math_size_t *a, const lh_math_size_t *b);

/**
 * @brief True if @p self and @p other have the same `width` and `height`
 *        (::lh_math_point_equals).
 */
lh_bool_t
lh_math_size_equals(const lh_math_size_t *self, const lh_math_size_t *other);

/**
 * @brief True if @p self is not lexicographically earlier than @p minimum
 *        (::lh_math_point_is_at_least).
 *
 * Order: `width`, then `height`.
 */
lh_bool_t
lh_math_size_is_at_least(const lh_math_size_t *self, const lh_math_size_t *minimum);

/**
 * @brief True if @p self is strictly lexicographically earlier than @p other
 *        (::lh_math_point_is_less).
 */
lh_bool_t
lh_math_size_is_less(const lh_math_size_t *self, const lh_math_size_t *other);

/**
 * @brief True if @p self is strictly lexicographically later than @p other
 *        (::lh_math_point_is_greater).
 */
lh_bool_t
lh_math_size_is_greater(const lh_math_size_t *self, const lh_math_size_t *other);

/**
 * @brief Test whether @p self is empty (zero or negative extent).
 */
lh_bool_t
lh_math_size_is_empty(const lh_math_size_t *self);

/* -- Component-wise -------------------------------------------------------- */

/**
 * @brief Component-wise minimum of @p a and @p b into @p out (::lh_math_point_min).
 */
lh_void
lh_math_size_min(const lh_math_size_t *a, const lh_math_size_t *b, lh_math_size_t *out);

/**
 * @brief Component-wise maximum of @p a and @p b into @p out (::lh_math_point_max).
 */
lh_void
lh_math_size_max(const lh_math_size_t *a, const lh_math_size_t *b, lh_math_size_t *out);

/**
 * @brief The shorter side of @p self: `min(width, height)`.
 */
lh_math_scalar_t
lh_math_size_min_side(const lh_math_size_t *self);

/* -- Set ops --------------------------------------------------------------- */

/**
 * @brief Inset @p self by `(@p dx, @p dy)` on each side (positive shrinks,
 *        negative grows): width `-= 2 * dx`, height `-= 2 * dy`.
 */
lh_void
lh_math_size_inset(const lh_math_size_t *self, lh_math_scalar_t dx, lh_math_scalar_t dy,
                   lh_math_size_t *out);

LH_COMPILER_EXTERN_C_END

#endif /* LH_MATH_SIZE_H */
