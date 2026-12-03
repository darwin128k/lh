/**
 * @file point.c
 * @brief One point of the drawing format: two coordinates.
 */

#include <lh/core/draw/point.h>

lh_bool_t
lh_draw_point_is_packable(const lh_math_point_t *self)
{
    return lh_draw_scalar_is_packable(lh_math_point_get_x(self)) &&
           lh_draw_scalar_is_packable(lh_math_point_get_y(self));
}

lh_void
lh_draw_point_pack(const lh_math_point_t *self, lh_byte_ptr out)
{
    lh_draw_scalar_pack(lh_math_point_get_x(self), out);
    lh_draw_scalar_pack(lh_math_point_get_y(self),
                        lh_ptr_add_by_offset(lh_byte_t, out, LH_DRAW_SCALAR_PACKED_SIZE));
}

lh_void
lh_draw_point_unpack(lh_math_point_t *self, const lh_byte_ptr in)
{
    lh_math_point_init(self, lh_draw_scalar_unpack(in),
                       lh_draw_scalar_unpack(
                           lh_ptr_add_by_offset(const lh_byte_t, in, LH_DRAW_SCALAR_PACKED_SIZE)));
}
