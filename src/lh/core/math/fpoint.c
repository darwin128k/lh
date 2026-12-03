/**
 * @file fpoint.c
 * @brief Implementation of lh/core/math/fpoint.h: the point body on ::lh_math_fscalar_t, and the
 *        conversions to and from the integer line.
 */

#include <lh/core/math/fpoint.h>

#include <lh/core/math/float/round.h>
#include <lh/core/math/point/body.h>

/* -- Conversions ----------------------------------------------------------- */

lh_void
lh_math_fpoint_to_point(lh_math_fpoint_t self, lh_math_point_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_point_t result;
    lh_math_point_init(lh_addr_of(result),
                       lh_cast_static(lh_math_scalar_t, lh_math_fpoint_get_x(lh_addr_of(self))),
                       lh_cast_static(lh_math_scalar_t, lh_math_fpoint_get_y(lh_addr_of(self))));
    lh_ptr_deref(out) = result;
}

lh_void
lh_math_fpoint_round_to_point(lh_math_fpoint_t self, lh_math_point_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_point_t result;
    lh_math_point_init(
        lh_addr_of(result),
        lh_cast_static(lh_math_scalar_t,
                       lh_math_float_ceil_to_int(lh_math_fpoint_get_x(lh_addr_of(self)) - 0.5f)),
        lh_cast_static(lh_math_scalar_t,
                       lh_math_float_ceil_to_int(lh_math_fpoint_get_y(lh_addr_of(self)) - 0.5f)));
    lh_ptr_deref(out) = result;
}

lh_void
lh_math_point_to_fpoint(lh_math_point_t self, lh_math_fpoint_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_fpoint_t result;
    lh_math_fpoint_init(lh_addr_of(result),
                        lh_cast_static(lh_math_fscalar_t, lh_math_point_get_x(lh_addr_of(self))),
                        lh_cast_static(lh_math_fscalar_t, lh_math_point_get_y(lh_addr_of(self))));
    lh_ptr_deref(out) = result;
}

lh_math_point_body(lh_math_fpoint, lh_math_fscalar_t)
