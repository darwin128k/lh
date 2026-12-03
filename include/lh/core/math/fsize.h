/**
 * @file fsize.h
 * @brief A 2D size of the fractional line: ::lh_math_fsize_t is ::lh_math_fpoint_t.
 *
 * Fractional geometry is the same chain as the integer one, on
 * ::lh_math_fscalar_t: ::lh_math_fscalar_t → ::lh_math_fpoint_t →
 * ::lh_math_fsize_t (the point type under a second name: `x` is width, `y`
 * is height) → ::lh_math_frect_t (origin + size). Every operation a size
 * shares with a point is the point's; the size adds ::lh_math_fsize_from_extent,
 * ::lh_math_fsize_is_empty, ::lh_math_fsize_min_side and ::lh_math_fsize_inset.
 *
 * ::lh_math_fsize_to_size narrows to the integer line by cast (truncates
 * toward zero), ::lh_math_size_to_fsize widens the other way; both are the
 * point conversions.
 *
 * Built only when ::LH_LIBRARY_OPTION_MATH_FPU is ON.
 */

#ifndef LH_MATH_FSIZE_H
#define LH_MATH_FSIZE_H

#include <lh/core/math/size.h>
#include <lh/core/math/fpoint.h>

/**
 * @typedef lh_math_fsize_t
 * @brief A 2D size: the fractional point type, `x` read as width and `y` as height.
 */
typedef struct lh_math_fpoint lh_math_fsize_t;

/* -- init ------------------------------------------------------------------ */

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Fill @p self from explicit extents (::lh_math_fpoint_init).
 */
lh_void
lh_math_fsize_init(lh_math_fsize_t *self, lh_math_fscalar_t width, lh_math_fscalar_t height);

/**
 * @brief Fill @p self with the empty size `(0, 0)` (::lh_math_fpoint_init_empty).
 */
lh_void
lh_math_fsize_init_empty(lh_math_fsize_t *self);

/* -- Accessors ------------------------------------------------------------- */

/**
 * @brief Width of @p self: the point's `x` (::lh_math_fpoint_get_x).
 */
lh_math_fscalar_t
lh_math_fsize_get_width(const lh_math_fsize_t *self);

/**
 * @brief Height of @p self: the point's `y` (::lh_math_fpoint_get_y).
 */
lh_math_fscalar_t
lh_math_fsize_get_height(const lh_math_fsize_t *self);

/**
 * @brief Set the width of @p self (::lh_math_fpoint_set_x).
 */
lh_void
lh_math_fsize_set_width(lh_math_fsize_t *self, lh_math_fscalar_t width);

/**
 * @brief Set the height of @p self (::lh_math_fpoint_set_y).
 */
lh_void
lh_math_fsize_set_height(lh_math_fsize_t *self, lh_math_fscalar_t height);

/* -- Conversions ----------------------------------------------------------- */

/**
 * @brief Narrow @p self to the integer line (::lh_math_fpoint_to_point).
 *
 * Casts each component to ::lh_math_scalar_t (truncates toward zero).
 */
lh_void
lh_math_fsize_to_size(lh_math_fsize_t self, lh_math_size_t *out);

/**
 * @brief Widen @p self to the fractional line (::lh_math_point_to_fpoint).
 *
 * Casts each ::lh_math_scalar_t to ::lh_math_fscalar_t.
 */
lh_void
lh_math_size_to_fsize(lh_math_size_t self, lh_math_fsize_t *out);

/* -- Queries --------------------------------------------------------------- */

/**
 * @brief Element-wise equality (::lh_math_fpoint_eq).
 */
lh_bool_t
lh_math_fsize_eq(const lh_math_fsize_t *a, const lh_math_fsize_t *b);

/**
 * @brief True if @p self and @p other have the same `width` and `height`
 *        (::lh_math_fpoint_equals).
 */
lh_bool_t
lh_math_fsize_equals(const lh_math_fsize_t *self, const lh_math_fsize_t *other);

/**
 * @brief True if @p self is not lexicographically earlier than @p minimum
 *        (::lh_math_fpoint_is_at_least).
 *
 * Order: `width`, then `height`.
 */
lh_bool_t
lh_math_fsize_is_at_least(const lh_math_fsize_t *self, const lh_math_fsize_t *minimum);

/**
 * @brief True if @p self is strictly lexicographically earlier than @p other
 *        (::lh_math_fpoint_is_less).
 */
lh_bool_t
lh_math_fsize_is_less(const lh_math_fsize_t *self, const lh_math_fsize_t *other);

/**
 * @brief True if @p self is strictly lexicographically later than @p other
 *        (::lh_math_fpoint_is_greater).
 */
lh_bool_t
lh_math_fsize_is_greater(const lh_math_fsize_t *self, const lh_math_fsize_t *other);

/* -- Component-wise -------------------------------------------------------- */

/**
 * @brief Component-wise minimum of @p a and @p b into @p out (::lh_math_fpoint_min).
 */
lh_void
lh_math_fsize_min(const lh_math_fsize_t *a, const lh_math_fsize_t *b, lh_math_fsize_t *out);

/**
 * @brief Component-wise maximum of @p a and @p b into @p out (::lh_math_fpoint_max).
 */
lh_void
lh_math_fsize_max(const lh_math_fsize_t *a, const lh_math_fsize_t *b, lh_math_fsize_t *out);

/**
 * @brief Size spanning from @p min (inclusive) to @p max (exclusive):
 *        `max - min` on each axis.
 */
lh_void
lh_math_fsize_from_extent(const lh_math_fpoint_t *min, const lh_math_fpoint_t *max,
                          lh_math_fsize_t *out);

/**
 * @brief Test whether @p self is empty (zero or negative extent).
 */
lh_bool_t
lh_math_fsize_is_empty(const lh_math_fsize_t *self);

/**
 * @brief The shorter side of @p self: `min(width, height)`.
 */
lh_math_fscalar_t
lh_math_fsize_min_side(const lh_math_fsize_t *self);

/* -- Set ops --------------------------------------------------------------- */

/**
 * @brief Inset @p self by `(@p dx, @p dy)` on each side (positive shrinks,
 *        negative grows): width `-= 2 * dx`, height `-= 2 * dy`.
 */
lh_void
lh_math_fsize_inset(const lh_math_fsize_t *self, lh_math_fscalar_t dx, lh_math_fscalar_t dy,
                    lh_math_fsize_t *out);

LH_COMPILER_EXTERN_C_END

#endif /* LH_MATH_FSIZE_H */
