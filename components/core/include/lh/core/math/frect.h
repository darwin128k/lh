/**
 * @file frect.h
 * @brief An axis-aligned rectangle whose components are ::lh_math_fscalar_t.
 *
 * Same shape as ::lh_math_rect_t: a ::lh_math_fpoint_t origin plus a
 * ::lh_math_fsize_t, half-open. The screen rectangle stays
 * ::lh_math_rect_t. ::lh_math_frect_to_rect narrows by cast (toward
 * zero). ::lh_math_rect_to_frect widens the other way.
 *
 * Empty rectangles follow ::lh_math_fsize_is_empty on the embedded size.
 *
 * Accessors return pointers to the embedded `origin` and `size`; scalar
 * components live on ::lh_math_fpoint_t / ::lh_math_fsize_t. The struct is
 * defined here only so those members can be embedded by value.
 */

#ifndef LH_MATH_FRECT_H
#define LH_MATH_FRECT_H

#include <lh/core/math/rect.h>
#include <lh/core/math/fsize.h>

/**
 * @struct lh_math_frect
 * @brief An axis-aligned rectangle of ::lh_math_fscalar_t components.
 */
struct lh_math_frect
{
    /** Members: ::lh_math_rect_fields. */
    lh_math_rect_fields(lh_math_fpoint_t, lh_math_fsize_t);
};
/** @copybrief lh_math_frect */
typedef struct lh_math_frect lh_math_frect_t;

/* -- Constructors ---------------------------------------------------------- */

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Make a `::lh_math_frect_t` from exclusive extent corners.
 *
 * @p max is exclusive (`origin + size`). Empty size yields
 * ::lh_math_rect_init_empty.
 */
lh_void
lh_math_frect_from_extent(const lh_math_fpoint_t *min, const lh_math_fpoint_t *max,
                          lh_math_frect_t *out);

/**
 * @brief Fill @p self from origin coordinates and extents.
 */
lh_void
lh_math_frect_init(lh_math_frect_t *self, lh_math_fscalar_t x, lh_math_fscalar_t y,
                   lh_math_fscalar_t width, lh_math_fscalar_t height);

/**
 * @brief Fill @p self from @p origin and @p size.
 */
lh_void
lh_math_frect_init_origin_size(lh_math_frect_t *self, lh_math_fpoint_t origin,
                               lh_math_fsize_t size);

/**
 * @brief Copy @p self into @p out: the same origin and the same size.
 *
 * The fractional line's ::lh_math_rect_copy.
 *
 * @param self The rectangle to copy; not ::lh_null.
 * @param out  Where the copy goes; not ::lh_null. May be @p self.
 */
lh_void
lh_math_frect_copy(const lh_math_frect_t *self, lh_math_frect_t *out);

/**
 * @brief Fill @p self with the empty rectangle sentinel `(0, 0)` size.
 */
lh_void
lh_math_frect_init_empty(lh_math_frect_t *self);

/* -- Accessors ------------------------------------------------------------- */

/**
 * @brief Pointer to the top-left corner of @p self.
 */
lh_math_fpoint_t *
lh_math_frect_get_origin_mut(lh_math_frect_t *self);

/**
 * @brief Const pointer to the top-left corner of @p self.
 */
const lh_math_fpoint_t *
lh_math_frect_get_origin(const lh_math_frect_t *self);

/**
 * @brief Pointer to the size of @p self.
 */
lh_math_fsize_t *
lh_math_frect_get_size_mut(lh_math_frect_t *self);

/**
 * @brief Const pointer to the size of @p self.
 */
const lh_math_fsize_t *
lh_math_frect_get_size(const lh_math_frect_t *self);

/**
 * @brief Replace the origin of @p self with @p origin.
 */
lh_void
lh_math_frect_set_origin(lh_math_frect_t *self, lh_math_fpoint_t origin);

/**
 * @brief Replace the size of @p self with @p size.
 */
lh_void
lh_math_frect_set_size(lh_math_frect_t *self, lh_math_fsize_t size);

/**
 * @brief Exclusive far corner: origin offset by size.
 */
lh_void
lh_math_frect_far(const lh_math_frect_t *self, lh_math_fpoint_t *out);

/**
 * @brief Element-wise minimum of the origins of @p a and @p b.
 */
lh_void
lh_math_frect_origin_min(const lh_math_frect_t *a, const lh_math_frect_t *b, lh_math_fpoint_t *out);

/**
 * @brief Element-wise maximum of the origins of @p a and @p b.
 */
lh_void
lh_math_frect_origin_max(const lh_math_frect_t *a, const lh_math_frect_t *b, lh_math_fpoint_t *out);

/**
 * @brief Element-wise minimum of the exclusive far corners of @p a and @p b.
 */
lh_void
lh_math_frect_far_min(const lh_math_frect_t *a, const lh_math_frect_t *b, lh_math_fpoint_t *out);

/**
 * @brief Element-wise maximum of the exclusive far corners of @p a and @p b.
 */
lh_void
lh_math_frect_far_max(const lh_math_frect_t *a, const lh_math_frect_t *b, lh_math_fpoint_t *out);

/* -- Conversions ----------------------------------------------------------- */

/**
 * @brief Narrow @p self to a screen rectangle.
 *
 * Casts the origin and the size (truncates toward zero).
 */
lh_void
lh_math_frect_to_rect(lh_math_frect_t self, lh_math_rect_t *out);

/**
 * @brief Widen @p self to a continuous rectangle.
 */
lh_void
lh_math_rect_to_frect(lh_math_rect_t self, lh_math_frect_t *out);

/* -- Queries --------------------------------------------------------------- */

/**
 * @brief Test whether @p self is empty (zero or negative extent).
 */
lh_bool_t
lh_math_frect_is_empty(const lh_math_frect_t *self);

/**
 * @brief Test whether @p self covers @p point (inclusive at top/left,
 *        exclusive at bottom/right).
 */
lh_bool_t
lh_math_frect_contains_point(const lh_math_frect_t *self, lh_math_fpoint_t point);

/**
 * @brief Test whether two rectangles share any non-empty area.
 */
lh_bool_t
lh_math_frect_intersects(const lh_math_frect_t *a, const lh_math_frect_t *b);

/**
 * @brief Element-wise equality.
 */
lh_bool_t
lh_math_frect_eq(const lh_math_frect_t *a, const lh_math_frect_t *b);

/**
 * @brief True if @p self and @p other have the same origin and size.
 */
lh_bool_t
lh_math_frect_equals(const lh_math_frect_t *self, const lh_math_frect_t *other);

/**
 * @brief True if @p self is not lexicographically earlier than @p minimum.
 *
 * Order: origin (::lh_math_fpoint_is_at_least), then size (::lh_math_fsize_is_at_least).
 */
lh_bool_t
lh_math_frect_is_at_least(const lh_math_frect_t *self, const lh_math_frect_t *minimum);

/**
 * @brief True if @p self is strictly lexicographically earlier than @p other.
 *
 * Same field order as ::lh_math_frect_is_at_least.
 */
lh_bool_t
lh_math_frect_is_less(const lh_math_frect_t *self, const lh_math_frect_t *other);

/**
 * @brief True if @p self is strictly lexicographically later than @p other.
 *
 * Same field order as ::lh_math_frect_is_at_least.
 */
lh_bool_t
lh_math_frect_is_greater(const lh_math_frect_t *self, const lh_math_frect_t *other);

/* -- Set ops --------------------------------------------------------------- */

/**
 * @brief Intersection of @p a and @p b. Returns ::lh_math_rect_init_empty if they
 *        do not overlap.
 */
lh_void
lh_math_frect_intersection(const lh_math_frect_t *a, const lh_math_frect_t *b,
                           lh_math_frect_t *out);

/**
 * @brief Union of @p a and @p b: the smallest rectangle containing both.
 *        Empty @p a or @p b returns the other.
 */
lh_void
lh_math_frect_union(const lh_math_frect_t *a, const lh_math_frect_t *b, lh_math_frect_t *out);

/**
 * @brief Translate @p self by `(@p dx, @p dy)`.
 */
lh_void
lh_math_frect_offset(const lh_math_frect_t *self, lh_math_fscalar_t dx, lh_math_fscalar_t dy,
                     lh_math_frect_t *out);

/**
 * @brief Inset @p self by `(@p dx, @p dy)` on each side (positive shrinks,
 *        negative grows).
 */
lh_void
lh_math_frect_inset(const lh_math_frect_t *self, lh_math_fscalar_t dx, lh_math_fscalar_t dy,
                    lh_math_frect_t *out);

/* -- Components ------------------------------------------------------------ */

/** @brief The left edge of @p self: the x of its origin. @param self Not ::lh_null. */
lh_math_fscalar_t
lh_math_frect_get_x(const lh_math_frect_t *self);

/** @brief The top edge of @p self: the y of its origin. @param self Not ::lh_null. */
lh_math_fscalar_t
lh_math_frect_get_y(const lh_math_frect_t *self);

/** @brief The width of @p self: the width of its size. @param self Not ::lh_null. */
lh_math_fscalar_t
lh_math_frect_get_width(const lh_math_frect_t *self);

/** @brief The height of @p self: the height of its size. @param self Not ::lh_null. */
lh_math_fscalar_t
lh_math_frect_get_height(const lh_math_frect_t *self);

/** @brief Move the left edge of @p self to @p x, its size unchanged. @param self Not ::lh_null. */
lh_void
lh_math_frect_set_x(lh_math_frect_t *self, lh_math_fscalar_t x);

/** @brief Move the top edge of @p self to @p y, its size unchanged. @param self Not ::lh_null. */
lh_void
lh_math_frect_set_y(lh_math_frect_t *self, lh_math_fscalar_t y);

/** @brief Make @p self @p width wide, its origin unchanged. @param self Not ::lh_null. */
lh_void
lh_math_frect_set_width(lh_math_frect_t *self, lh_math_fscalar_t width);

/** @brief Make @p self @p height high, its origin unchanged. @param self Not ::lh_null. */
lh_void
lh_math_frect_set_height(lh_math_frect_t *self, lh_math_fscalar_t height);

/**
 * @brief Build a `::lh_math_frect_t` from min/max scalars (Win32-style:
 *        left, top, right, bottom — right/bottom are exclusive).
 */
lh_void
lh_math_frect_from_min_max(lh_math_fscalar_t x_min, lh_math_fscalar_t y_min,
                           lh_math_fscalar_t x_max, lh_math_fscalar_t y_max, lh_math_frect_t *out);

/**
 * @brief The intersection of @p a and @p b into @p out (::lh_math_frect_intersection),
 *        and whether it holds anything.
 * @return ::lh_bool_false when they do not overlap (@p out is then empty);
 *         ::lh_bool_true otherwise.
 */
lh_bool_t
lh_math_frect_try_get_intersection(const lh_math_frect_t *a, const lh_math_frect_t *b,
                                   lh_math_frect_t *out);

/**
 * @brief What is left of @p a once @p b is taken out of it: up to
 *        ::LH_MATH_RECT_DIFFERENCE_CAPACITY rectangles in @p out.
 *
 * The fractional line's ::lh_math_rect_get_difference: the strips of @p a
 * around the part @p b covers — left, right, above, below, in that order.
 * They never overlap each other, are never empty, and together are exactly
 * @p a without the part @p b covers.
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
lh_math_frect_get_difference(const lh_math_frect_t *a, const lh_math_frect_t *b,
                             lh_math_frect_t *out);

LH_COMPILER_EXTERN_C_END

#endif /* LH_MATH_FRECT_H */
