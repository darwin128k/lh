/**
 * @file rect.c
 * @brief One rectangle of the drawing format: origin and size.
 */

#include <lh/core/draw/rect.h>

lh_bool_t
lh_draw_rect_is_packable(const lh_math_rect_t *self)
{
    return lh_draw_point_is_packable(lh_math_rect_get_origin(self)) &&
           lh_draw_point_is_packable(lh_math_rect_get_size(self));
}

lh_void
lh_draw_rect_pack(const lh_math_rect_t *self, lh_byte_ptr out)
{
    lh_draw_point_pack(lh_math_rect_get_origin(self), out);
    lh_draw_point_pack(lh_math_rect_get_size(self),
                       lh_ptr_add_by_offset(lh_byte_t, out, LH_DRAW_POINT_PACKED_SIZE));
}

lh_void
lh_draw_rect_unpack(lh_math_rect_t *self, const lh_byte_ptr in)
{
    lh_draw_point_unpack(lh_math_rect_get_origin_mut(self), in);
    lh_draw_point_unpack(lh_math_rect_get_size_mut(self),
                         lh_ptr_add_by_offset(const lh_byte_t, in, LH_DRAW_POINT_PACKED_SIZE));
}
