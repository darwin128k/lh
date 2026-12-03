/**
 * @file fsize.c
 * @brief Implementation of lh/core/math/fsize.h: the fractional point's
 *        operations under width / height names, plus what only a size has.
 */

#include <lh/core/math/fsize.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/math.h>

/* -- Accessors ------------------------------------------------------------- */

lh_math_fscalar_t
lh_math_fsize_get_width(const lh_math_fsize_t *self)
{
    return lh_math_fpoint_get_x(self);
}

lh_math_fscalar_t
lh_math_fsize_get_height(const lh_math_fsize_t *self)
{
    return lh_math_fpoint_get_y(self);
}

lh_void
lh_math_fsize_set_width(lh_math_fsize_t *self, lh_math_fscalar_t width)
{
    lh_math_fpoint_set_x(self, width);
}

lh_void
lh_math_fsize_set_height(lh_math_fsize_t *self, lh_math_fscalar_t height)
{
    lh_math_fpoint_set_y(self, height);
}

/* -- init ------------------------------------------------------------------ */

lh_void
lh_math_fsize_init(lh_math_fsize_t *self, lh_math_fscalar_t width, lh_math_fscalar_t height)
{
    lh_math_fpoint_init(self, width, height);
}

lh_void
lh_math_fsize_init_empty(lh_math_fsize_t *self)
{
    lh_math_fpoint_init_empty(self);
}

lh_void
lh_math_fsize_from_extent(const lh_math_fpoint_t *min, const lh_math_fpoint_t *max,
                          lh_math_fsize_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_fsize_t s;
    lh_math_fsize_init(lh_addr_of(s), lh_math_fpoint_get_x(max) - lh_math_fpoint_get_x(min),
                       lh_math_fpoint_get_y(max) - lh_math_fpoint_get_y(min));
    lh_ptr_deref(out) = s;
}

/* -- Conversions ----------------------------------------------------------- */

lh_void
lh_math_fsize_to_size(lh_math_fsize_t self, lh_math_size_t *out)
{
    lh_math_fpoint_to_point(self, out);
}

lh_void
lh_math_size_to_fsize(lh_math_size_t self, lh_math_fsize_t *out)
{
    lh_math_point_to_fpoint(self, out);
}

/* -- Queries --------------------------------------------------------------- */

lh_bool_t
lh_math_fsize_eq(const lh_math_fsize_t *a, const lh_math_fsize_t *b)
{
    return lh_math_fpoint_eq(a, b);
}

lh_bool_t
lh_math_fsize_equals(const lh_math_fsize_t *self, const lh_math_fsize_t *other)
{
    return lh_math_fpoint_equals(self, other);
}

lh_bool_t
lh_math_fsize_is_at_least(const lh_math_fsize_t *self, const lh_math_fsize_t *minimum)
{
    return lh_math_fpoint_is_at_least(self, minimum);
}

lh_bool_t
lh_math_fsize_is_less(const lh_math_fsize_t *self, const lh_math_fsize_t *other)
{
    return lh_math_fpoint_is_less(self, other);
}

lh_bool_t
lh_math_fsize_is_greater(const lh_math_fsize_t *self, const lh_math_fsize_t *other)
{
    return lh_math_fpoint_is_greater(self, other);
}

lh_bool_t
lh_math_fsize_is_empty(const lh_math_fsize_t *self)
{
    return lh_math_le(lh_math_fsize_get_width(self), 0) ||
           lh_math_le(lh_math_fsize_get_height(self), 0);
}

/* -- Component-wise -------------------------------------------------------- */

lh_void
lh_math_fsize_min(const lh_math_fsize_t *a, const lh_math_fsize_t *b, lh_math_fsize_t *out)
{
    lh_math_fpoint_min(a, b, out);
}

lh_void
lh_math_fsize_max(const lh_math_fsize_t *a, const lh_math_fsize_t *b, lh_math_fsize_t *out)
{
    lh_math_fpoint_max(a, b, out);
}

lh_math_fscalar_t
lh_math_fsize_min_side(const lh_math_fsize_t *self)
{
    return lh_math_min(lh_math_fsize_get_width(self), lh_math_fsize_get_height(self));
}

/* -- Set ops --------------------------------------------------------------- */

lh_void
lh_math_fsize_inset(const lh_math_fsize_t *self, lh_math_fscalar_t dx, lh_math_fscalar_t dy,
                    lh_math_fsize_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_fsize_t s;
    lh_math_fsize_init(lh_addr_of(s), lh_math_fsize_get_width(self) - dx - dx,
                       lh_math_fsize_get_height(self) - dy - dy);
    lh_ptr_deref(out) = s;
}
