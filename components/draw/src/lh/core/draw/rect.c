/**
 * @file rect.c
 * @brief One rectangle of the drawing format: origin and size.
 */

#include <lh/core/draw/rect.h>

#include <lh/core/math/floor.h>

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

lh_void
lh_draw_rect_round_out_s32(const lh_math_rect_t *self, const lh_math_size_t *cell,
                           lh_math_rect_t *out)
{
    const lh_s32_t width = lh_math_size_get_width(cell);
    const lh_s32_t height = lh_math_size_get_height(cell);
    const lh_s32_t x = lh_math_rect_get_x(self);
    const lh_s32_t y = lh_math_rect_get_y(self);
    const lh_s32_t x_end = x + lh_math_rect_get_width(self);
    const lh_s32_t y_end = y + lh_math_rect_get_height(self);
    lh_s32_t left;
    lh_s32_t right;
    if (width > 0 && (width & (width - 1)) == 0)
    {
        const lh_u32_t mask = lh_cast_static(lh_u32_t, width - 1);
        left = (x >= 0) ? lh_cast_static(lh_s32_t, lh_cast_static(lh_u32_t, x) & ~mask)
                        : -lh_cast_static(lh_s32_t, (lh_cast_static(lh_u32_t, -x) + mask) & ~mask);
        right = (x_end >= 0)
                    ? lh_cast_static(lh_s32_t, (lh_cast_static(lh_u32_t, x_end) + mask) & ~mask)
                    : -lh_cast_static(lh_s32_t, lh_cast_static(lh_u32_t, -x_end) & ~mask);
    }
    else
    {
        left = lh_math_floor_div_s32(x, width) * width;
        right = -lh_math_floor_div_s32(-x_end, width) * width;
    }
    lh_s32_t top;
    lh_s32_t bottom;
    if (height > 0 && (height & (height - 1)) == 0)
    {
        const lh_u32_t mask = lh_cast_static(lh_u32_t, height - 1);
        top = (y >= 0) ? lh_cast_static(lh_s32_t, lh_cast_static(lh_u32_t, y) & ~mask)
                       : -lh_cast_static(lh_s32_t, (lh_cast_static(lh_u32_t, -y) + mask) & ~mask);
        bottom = (y_end >= 0)
                     ? lh_cast_static(lh_s32_t, (lh_cast_static(lh_u32_t, y_end) + mask) & ~mask)
                     : -lh_cast_static(lh_s32_t, lh_cast_static(lh_u32_t, -y_end) & ~mask);
    }
    else
    {
        top = lh_math_floor_div_s32(y, height) * height;
        bottom = -lh_math_floor_div_s32(-y_end, height) * height;
    }
    lh_math_rect_init(out, lh_cast_static(lh_math_scalar_t, left),
                      lh_cast_static(lh_math_scalar_t, top),
                      lh_cast_static(lh_math_scalar_t, right - left),
                      lh_cast_static(lh_math_scalar_t, bottom - top));
}

lh_void
lh_draw_rect_round_out(const lh_math_rect_t *self, const lh_math_size_t *cell, lh_math_rect_t *out)
{
    if (lh_math_rect_is_empty(self))
    {
        lh_math_rect_init_empty(out);
        return;
    }
    /* Coordinates of the format, and a cell that fits one, keep every sum
       and product here inside 32 bits: no 64-bit division. */
    if (lh_draw_rect_is_packable(self) && lh_draw_point_is_packable(cell))
    {
        lh_draw_rect_round_out_s32(self, cell, out);
        return;
    }
    const lh_s64_t width = lh_math_size_get_width(cell);
    const lh_s64_t height = lh_math_size_get_height(cell);
    const lh_s64_t x = lh_math_rect_get_x(self);
    const lh_s64_t y = lh_math_rect_get_y(self);
    /* Down to the line at or before the near edge, up to the one at or after
       the far edge: the far edge rounds up as the negated floor of its negation. */
    const lh_s64_t left = lh_math_floor_div(x, width) * width;
    const lh_s64_t top = lh_math_floor_div(y, height) * height;
    const lh_s64_t right = -lh_math_floor_div(-(x + lh_math_rect_get_width(self)), width) * width;
    const lh_s64_t bottom =
        -lh_math_floor_div(-(y + lh_math_rect_get_height(self)), height) * height;
    lh_math_rect_init(out, lh_cast_static(lh_math_scalar_t, left),
                      lh_cast_static(lh_math_scalar_t, top),
                      lh_cast_static(lh_math_scalar_t, right - left),
                      lh_cast_static(lh_math_scalar_t, bottom - top));
}
