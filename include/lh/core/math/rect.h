/**
 * @file rect.h
 * @brief An axis-aligned rectangle: ::lh_math_rect_t of an `origin` (top-left)
 *        plus a `size`, half-open.
 *
 * `width = 10` covers columns `[origin.x, origin.x + 10)`, i.e. `origin.x`
 * through `origin.x + 9`.
 *
 * Empty rectangles follow ::lh_math_size_is_empty on the embedded size:
 * ::lh_math_rect_is_empty and ::lh_math_rect_intersection share that
 * definition, so an "empty" output is canonical regardless of which
 * operation produced it.
 *
 * Accessors return pointers to the embedded `origin` and `size`; scalar
 * components live on ::lh_math_point_t / ::lh_math_size_t. The struct is
 * defined here only so those members can be embedded by value.
 */

#ifndef LH_MATH_RECT_H
#define LH_MATH_RECT_H

#include <lh/core/math/rect/fields.h>
#include <lh/core/math/size.h>
#include <lh/core/size.h>

/**
 * @struct lh_math_rect
 * @brief An axis-aligned rectangle: `origin` plus `size`, half-open.
 */
struct lh_math_rect
{
    /** Members: ::lh_math_rect_fields. */
    lh_math_rect_fields(lh_math_point_t, lh_math_size_t);
};
/** @copybrief lh_math_rect */
typedef struct lh_math_rect lh_math_rect_t;

/**
 * @def LH_MATH_RECT_DIFFERENCE_CAPACITY
 * @brief The most rectangles the difference of two rectangles has: a strip
 *        left of the covered part, one right of it, one above, one below.
 */
#define LH_MATH_RECT_DIFFERENCE_CAPACITY 4U

/* -- init / from ----------------------------------------------------------- */

/* -- Accessors ------------------------------------------------------------- */

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Pointer to the top-left corner of @p self.
 */
lh_math_point_t *
lh_math_rect_get_origin_mut(lh_math_rect_t *self);

/**
 * @brief Const pointer to the top-left corner of @p self.
 */
const lh_math_point_t *
lh_math_rect_get_origin(const lh_math_rect_t *self);

/**
 * @brief Pointer to the size of @p self.
 */
lh_math_size_t *
lh_math_rect_get_size_mut(lh_math_rect_t *self);

/**
 * @brief Const pointer to the size of @p self.
 */
const lh_math_size_t *
lh_math_rect_get_size(const lh_math_rect_t *self);

/** @brief The left edge of @p self: the x of its origin. @param self Not ::lh_null. */
lh_math_scalar_t
lh_math_rect_get_x(const lh_math_rect_t *self);

/** @brief The top edge of @p self: the y of its origin. @param self Not ::lh_null. */
lh_math_scalar_t
lh_math_rect_get_y(const lh_math_rect_t *self);

/** @brief The width of @p self: the width of its size. @param self Not ::lh_null. */
lh_math_scalar_t
lh_math_rect_get_width(const lh_math_rect_t *self);

/** @brief The height of @p self: the height of its size. @param self Not ::lh_null. */
lh_math_scalar_t
lh_math_rect_get_height(const lh_math_rect_t *self);

/** @brief Move the left edge of @p self to @p x, its size unchanged. @param self Not ::lh_null. */
lh_void
lh_math_rect_set_x(lh_math_rect_t *self, lh_math_scalar_t x);

/** @brief Move the top edge of @p self to @p y, its size unchanged. @param self Not ::lh_null. */
lh_void
lh_math_rect_set_y(lh_math_rect_t *self, lh_math_scalar_t y);

/** @brief Make @p self @p width wide, its origin unchanged. @param self Not ::lh_null. */
lh_void
lh_math_rect_set_width(lh_math_rect_t *self, lh_math_scalar_t width);

/** @brief Make @p self @p height high, its origin unchanged. @param self Not ::lh_null. */
lh_void
lh_math_rect_set_height(lh_math_rect_t *self, lh_math_scalar_t height);

/**
 * @brief Replace the origin of @p self with @p origin.
 */
lh_void
lh_math_rect_set_origin(lh_math_rect_t *self, lh_math_point_t origin);

/**
 * @brief Replace the size of @p self with @p size.
 */
lh_void
lh_math_rect_set_size(lh_math_rect_t *self, lh_math_size_t size);

/**
 * @brief Exclusive far corner: origin offset by size.
 */
lh_void
lh_math_rect_far(const lh_math_rect_t *self, lh_math_point_t *out);

/**
 * @brief Element-wise minimum of the origins of @p a and @p b.
 */
lh_void
lh_math_rect_origin_min(const lh_math_rect_t *a, const lh_math_rect_t *b, lh_math_point_t *out);

/**
 * @brief Element-wise maximum of the origins of @p a and @p b.
 */
lh_void
lh_math_rect_origin_max(const lh_math_rect_t *a, const lh_math_rect_t *b, lh_math_point_t *out);

/* -- Queries --------------------------------------------------------------- */

/**
 * @brief Test whether @p self is empty (::lh_math_size_is_empty on its size).
 */
lh_bool_t
lh_math_rect_is_empty(const lh_math_rect_t *self);

/**
 * @brief Element-wise equality.
 */
lh_bool_t
lh_math_rect_eq(const lh_math_rect_t *a, const lh_math_rect_t *b);

/**
 * @brief True if @p self is not lexicographically earlier than @p minimum.
 *
 * Order: origin (::lh_math_point_is_at_least), then size (::lh_math_size_is_at_least).
 */
lh_bool_t
lh_math_rect_is_at_least(const lh_math_rect_t *self, const lh_math_rect_t *minimum);

/**
 * @brief Fill @p self from @p origin and @p size.
 */
lh_void
lh_math_rect_init_origin_size(lh_math_rect_t *self, lh_math_point_t origin, lh_math_size_t size);

/**
 * @brief Copy @p self into @p out: the same origin and the same size.
 *
 * The rectangle's own way to carry a rectangle from one place to another, for
 * the code that holds one: what an assignment of the whole struct would do, done
 * through the setters of the rectangle.
 *
 * @param self The rectangle to copy; not ::lh_null.
 * @param out  Where the copy goes; not ::lh_null. May be @p self.
 */
lh_void
lh_math_rect_copy(const lh_math_rect_t *self, lh_math_rect_t *out);

/**
 * @brief Element-wise minimum of the exclusive far corners of @p a and @p b.
 */
lh_void
lh_math_rect_far_min(const lh_math_rect_t *a, const lh_math_rect_t *b, lh_math_point_t *out);

/**
 * @brief Element-wise maximum of the exclusive far corners of @p a and @p b.
 */
lh_void
lh_math_rect_far_max(const lh_math_rect_t *a, const lh_math_rect_t *b, lh_math_point_t *out);

/**
 * @brief Test whether @p self covers @p point (inclusive at top/left,
 *        exclusive at bottom/right).
 */
lh_bool_t
lh_math_rect_contains_point(const lh_math_rect_t *self, lh_math_point_t point);

/**
 * @brief True if @p self and @p other have the same origin and size.
 */
lh_bool_t
lh_math_rect_equals(const lh_math_rect_t *self, const lh_math_rect_t *other);

/**
 * @brief True if @p self is strictly lexicographically earlier than @p other.
 *
 * Same field order as ::lh_math_rect_is_at_least.
 */
lh_bool_t
lh_math_rect_is_less(const lh_math_rect_t *self, const lh_math_rect_t *other);

/**
 * @brief Fill @p self from origin coordinates and extents.
 */
lh_void
lh_math_rect_init(lh_math_rect_t *self, lh_math_scalar_t x, lh_math_scalar_t y,
                  lh_math_scalar_t width, lh_math_scalar_t height);

/**
 * @brief True if @p self is strictly lexicographically later than @p other.
 *
 * Same field order as ::lh_math_rect_is_at_least.
 */
lh_bool_t
lh_math_rect_is_greater(const lh_math_rect_t *self, const lh_math_rect_t *other);

/**
 * @brief Translate @p self by `(@p dx, @p dy)`.
 */
lh_void
lh_math_rect_offset(const lh_math_rect_t *self, lh_math_scalar_t dx, lh_math_scalar_t dy,
                    lh_math_rect_t *out);

/**
 * @brief Inset @p self by `(@p dx, @p dy)` on each side (positive shrinks,
 *        negative grows).
 */
lh_void
lh_math_rect_inset(const lh_math_rect_t *self, lh_math_scalar_t dx, lh_math_scalar_t dy,
                   lh_math_rect_t *out);

/**
 * @brief Fill @p self with the empty rectangle sentinel `(0, 0)` size.
 */
lh_void
lh_math_rect_init_empty(lh_math_rect_t *self);

/**
 * @brief Build a `::lh_math_rect_t` from exclusive extent corners.
 *
 * @p max is exclusive (`origin + size`). Empty size yields an empty rectangle.
 */
lh_void
lh_math_rect_from_extent(const lh_math_point_t *min, const lh_math_point_t *max,
                         lh_math_rect_t *out);

/**
 * @brief Build a `::lh_math_rect_t` from min/max scalars (Win32-style:
 *        left, top, right, bottom — right/bottom are exclusive).
 */
lh_void
lh_math_rect_from_min_max(lh_math_scalar_t x_min, lh_math_scalar_t y_min, lh_math_scalar_t x_max,
                          lh_math_scalar_t y_max, lh_math_rect_t *out);

/* -- Set ops --------------------------------------------------------------- */

/**
 * @brief Intersection of @p a and @p b. Returns ::lh_math_rect_init_empty if they do
 *        not overlap.
 */
lh_void
lh_math_rect_intersection(const lh_math_rect_t *a, const lh_math_rect_t *b, lh_math_rect_t *out);

/**
 * @brief Union of @p a and @p b: the smallest rectangle containing both.
 *        Empty @p a or @p b returns the other.
 */
lh_void
lh_math_rect_union(const lh_math_rect_t *a, const lh_math_rect_t *b, lh_math_rect_t *out);

/**
 * @brief Test whether two rectangles share any non-empty area.
 */
lh_bool_t
lh_math_rect_intersects(const lh_math_rect_t *a, const lh_math_rect_t *b);

/**
 * @brief The intersection of @p a and @p b into @p out (::lh_math_rect_intersection),
 *        and whether it holds anything.
 * @return ::lh_bool_false when they do not overlap (@p out is then empty);
 *         ::lh_bool_true otherwise.
 */
lh_bool_t
lh_math_rect_try_get_intersection(const lh_math_rect_t *a, const lh_math_rect_t *b,
                                  lh_math_rect_t *out);

/**
 * @brief What is left of @p a once @p b is taken out of it: up to
 *        ::LH_MATH_RECT_DIFFERENCE_CAPACITY rectangles in @p out.
 *
 * The rectangles are the strips of @p a around the part @p b covers: left of
 * it and right of it (each the whole height of @p a), then above it and below
 * it (each as wide as the covered part). They are written in that order, never
 * overlap each other, are never empty, and together are exactly @p a without
 * the part @p b covers.
 *
 * @param a   The rectangle to cut; an empty one leaves nothing.
 * @param b   The rectangle to take out; one that misses @p a leaves it whole.
 * @param out Room for ::LH_MATH_RECT_DIFFERENCE_CAPACITY rectangles; must not
 *            be null and must not be @p a or @p b.
 * @return How many rectangles were written: `0` when @p a is empty or @p b
 *         covers it whole, `1` when @p b misses @p a, up to
 *         ::LH_MATH_RECT_DIFFERENCE_CAPACITY otherwise.
 */
lh_usize_t
lh_math_rect_get_difference(const lh_math_rect_t *a, const lh_math_rect_t *b, lh_math_rect_t *out);

LH_COMPILER_EXTERN_C_END

#endif /* LH_MATH_RECT_H */
