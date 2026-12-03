/**
 * @file size.c
 * @brief Implementation of lh/core/math/size.h: the point's operations under
 *        width / height names, plus what only a size has.
 */

#include <lh/core/math/size.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/math.h>

/* -- Accessors ------------------------------------------------------------- */

lh_math_scalar_t
lh_math_size_get_width(const lh_math_size_t *self)
{
    return lh_math_point_get_x(self);
}

lh_math_scalar_t
lh_math_size_get_height(const lh_math_size_t *self)
{
    return lh_math_point_get_y(self);
}

lh_void
lh_math_size_set_width(lh_math_size_t *self, lh_math_scalar_t width)
{
    lh_math_point_set_x(self, width);
}

lh_void
lh_math_size_set_height(lh_math_size_t *self, lh_math_scalar_t height)
{
    lh_math_point_set_y(self, height);
}

/* -- init ------------------------------------------------------------------ */

lh_void
lh_math_size_init(lh_math_size_t *self, lh_math_scalar_t width, lh_math_scalar_t height)
{
    lh_math_point_init(self, width, height);
}

lh_void
lh_math_size_init_empty(lh_math_size_t *self)
{
    lh_math_point_init_empty(self);
}

/* -- Queries --------------------------------------------------------------- */

lh_bool_t
lh_math_size_eq(const lh_math_size_t *a, const lh_math_size_t *b)
{
    return lh_math_point_eq(a, b);
}

lh_bool_t
lh_math_size_equals(const lh_math_size_t *self, const lh_math_size_t *other)
{
    return lh_math_point_equals(self, other);
}

lh_bool_t
lh_math_size_is_at_least(const lh_math_size_t *self, const lh_math_size_t *minimum)
{
    return lh_math_point_is_at_least(self, minimum);
}

lh_bool_t
lh_math_size_is_less(const lh_math_size_t *self, const lh_math_size_t *other)
{
    return lh_math_point_is_less(self, other);
}

lh_bool_t
lh_math_size_is_greater(const lh_math_size_t *self, const lh_math_size_t *other)
{
    return lh_math_point_is_greater(self, other);
}

/* -- Component-wise -------------------------------------------------------- */

lh_void
lh_math_size_min(const lh_math_size_t *a, const lh_math_size_t *b, lh_math_size_t *out)
{
    lh_math_point_min(a, b, out);
}

lh_void
lh_math_size_max(const lh_math_size_t *a, const lh_math_size_t *b, lh_math_size_t *out)
{
    lh_math_point_max(a, b, out);
}

lh_void
lh_math_size_from_extent(const lh_math_point_t *min, const lh_math_point_t *max,
                         lh_math_size_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_size_t s;
    lh_math_size_init(lh_addr_of(s), lh_math_point_get_x(max) - lh_math_point_get_x(min),
                      lh_math_point_get_y(max) - lh_math_point_get_y(min));
    lh_ptr_deref(out) = s;
}

lh_bool_t
lh_math_size_is_empty(const lh_math_size_t *self)
{
    return lh_math_le(lh_math_size_get_width(self), 0) ||
           lh_math_le(lh_math_size_get_height(self), 0);
}

lh_math_scalar_t
lh_math_size_min_side(const lh_math_size_t *self)
{
    return lh_math_min(lh_math_size_get_width(self), lh_math_size_get_height(self));
}

/* -- Set ops --------------------------------------------------------------- */

lh_void
lh_math_size_inset(const lh_math_size_t *self, lh_math_scalar_t dx, lh_math_scalar_t dy,
                   lh_math_size_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_size_t s;
    lh_math_size_init(lh_addr_of(s), lh_math_size_get_width(self) - dx - dx,
                      lh_math_size_get_height(self) - dy - dy);
    lh_ptr_deref(out) = s;
}
