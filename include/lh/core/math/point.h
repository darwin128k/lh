/**
 * @file point.h
 * @brief A 2D point: ::lh_math_point_t with ::lh_math_scalar_t `x, y`.
 *
 * `x` is horizontal, `y` is vertical (top-left origin, like every OS window
 * coordinate system).
 *
 * Fields are not part of the public API: read and mutate them through the
 * `lh_math_point_get_*` / `lh_math_point_set_*` accessors. The struct is
 * defined here only so it can be embedded by value (e.g. as
 * `lh_math_rect_t::origin`).
 */

#ifndef LH_MATH_POINT_H
#define LH_MATH_POINT_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/math/scalar.h>
#include <lh/core/math/point/fields.h>
#include <lh/core/void.h>

/**
 * @struct lh_math_point
 * @brief A 2D point: `x` is horizontal, `y` is vertical.
 */
struct lh_math_point
{
    /** Members: ::lh_math_point_fields. */
    lh_math_point_fields(lh_math_scalar_t);
};
/** @copybrief lh_math_point */
typedef struct lh_math_point lh_math_point_t;

/* -- init ------------------------------------------------------------------ */

/* -- Accessors ------------------------------------------------------------- */

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief X coordinate of @p self.
 */
lh_math_scalar_t
lh_math_point_get_x(const lh_math_point_t *self);

/**
 * @brief Y coordinate of @p self.
 */
lh_math_scalar_t
lh_math_point_get_y(const lh_math_point_t *self);

/**
 * @brief Set the X coordinate of @p self.
 */
lh_void
lh_math_point_set_x(lh_math_point_t *self, lh_math_scalar_t x);

/**
 * @brief Set the Y coordinate of @p self.
 */
lh_void
lh_math_point_set_y(lh_math_point_t *self, lh_math_scalar_t y);

/**
 * @brief Fill @p self from explicit coordinates.
 */
lh_void
lh_math_point_init(lh_math_point_t *self, lh_math_scalar_t x, lh_math_scalar_t y);

/* -- Queries --------------------------------------------------------------- */

/**
 * @brief Element-wise equality.
 */
lh_bool_t
lh_math_point_eq(const lh_math_point_t *a, const lh_math_point_t *b);

/**
 * @brief True if @p self is not lexicographically earlier than @p minimum.
 *
 * Order: `x`, then `y`.
 */
lh_bool_t
lh_math_point_is_at_least(const lh_math_point_t *self, const lh_math_point_t *minimum);

/**
 * @brief Test whether @p self lies in the half-open extent `[@p min, @p max)`.
 */
lh_bool_t
lh_math_point_in_extent(const lh_math_point_t *self, const lh_math_point_t *min,
                        const lh_math_point_t *max);

/**
 * @brief Fill @p self with the origin `(0, 0)`.
 */
lh_void
lh_math_point_init_empty(lh_math_point_t *self);

/**
 * @brief True if @p self and @p other have the same `x` and `y`.
 */
lh_bool_t
lh_math_point_equals(const lh_math_point_t *self, const lh_math_point_t *other);

/**
 * @brief True if @p self is strictly lexicographically earlier than @p other.
 *
 * Same field order as ::lh_math_point_is_at_least.
 */
lh_bool_t
lh_math_point_is_less(const lh_math_point_t *self, const lh_math_point_t *other);

/**
 * @brief Element-wise minimum of @p a and @p b.
 */
lh_void
lh_math_point_min(const lh_math_point_t *a, const lh_math_point_t *b, lh_math_point_t *out);

/**
 * @brief Element-wise maximum of @p a and @p b.
 */
lh_void
lh_math_point_max(const lh_math_point_t *a, const lh_math_point_t *b, lh_math_point_t *out);

/* -- Set ops --------------------------------------------------------------- */

/**
 * @brief Translate @p self by `(@p dx, @p dy)`.
 */
lh_void
lh_math_point_offset(const lh_math_point_t *self, lh_math_scalar_t dx, lh_math_scalar_t dy,
                     lh_math_point_t *out);

/**
 * @brief True if @p self is strictly lexicographically later than @p other.
 *
 * Same field order as ::lh_math_point_is_at_least.
 */
lh_bool_t
lh_math_point_is_greater(const lh_math_point_t *self, const lh_math_point_t *other);

/**
 * @brief Exclusive far corner: @p self offset by @p size (`x + width`, `y + height`).
 *
 * @p size is an ::lh_math_size_t, which is this point type (`x` is the width,
 * `y` the height); it is spelled as a point here because size.h is built on
 * this header.
 */
lh_void
lh_math_point_offset_size(const lh_math_point_t *self, const lh_math_point_t *size,
                          lh_math_point_t *out);

LH_COMPILER_EXTERN_C_END

#endif /* LH_MATH_POINT_H */
