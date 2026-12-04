/**
 * @file target.c
 * @brief A pixel buffer in memory, and the reference rasterizer into it.
 */

#include <lh/core/draw/target.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/memory.h>
#include <lh/core/util/return.h>

const lh_byte_t *
lh_draw_target_get_pixels(const lh_draw_target_t *self)
{
    lh_assert_runtime_ref(self);
    return self->pixels;
}

lh_byte_t *
lh_draw_target_get_pixels_mut(lh_draw_target_t *self)
{
    lh_assert_runtime_ref(self);
    return self->pixels;
}

lh_void
lh_draw_target_set_pixels(lh_draw_target_t *self, lh_byte_t *pixels)
{
    lh_assert_runtime_ref(self);
    self->pixels = pixels;
}

const lh_math_size_t *
lh_draw_target_get_size(const lh_draw_target_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->size);
}

lh_math_size_t *
lh_draw_target_get_size_mut(lh_draw_target_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->size);
}

lh_usize_t
lh_draw_target_get_stride(const lh_draw_target_t *self)
{
    lh_assert_runtime_ref(self);
    return self->stride;
}

lh_void
lh_draw_target_set_stride(lh_draw_target_t *self, lh_usize_t stride)
{
    lh_assert_runtime_ref(self);
    self->stride = stride;
}

lh_void
lh_draw_target_init(lh_draw_target_t *self, lh_byte_t *pixels, lh_math_scalar_t width,
                    lh_math_scalar_t height, lh_usize_t stride)
{
    lh_draw_target_set_pixels(self, pixels);
    lh_math_size_init(lh_draw_target_get_size_mut(self), width, height);
    lh_draw_target_set_stride(self, stride);
}

lh_void
lh_draw_target_get_bounds(const lh_draw_target_t *self, lh_math_rect_t *out)
{
    const lh_math_size_t *size = lh_draw_target_get_size(self);
    lh_math_rect_init(out, 0, 0, lh_math_size_get_width(size), lh_math_size_get_height(size));
}

lh_usize_t
lh_draw_target_get_offset(const lh_draw_target_t *self, lh_math_scalar_t x, lh_math_scalar_t y)
{
    return lh_cast_static(lh_usize_t, y) * lh_draw_target_get_stride(self) +
           lh_cast_static(lh_usize_t, x) * LH_DRAW_COLOR_PACKED_SIZE;
}

lh_byte_t *
lh_draw_target_get_pixel_mut(lh_draw_target_t *self, lh_math_scalar_t x, lh_math_scalar_t y)
{
    return lh_ptr_add_by_offset(lh_byte_t, lh_draw_target_get_pixels_mut(self),
                                lh_draw_target_get_offset(self, x, y));
}

const lh_byte_t *
lh_draw_target_get_pixel(const lh_draw_target_t *self, lh_math_scalar_t x, lh_math_scalar_t y)
{
    return lh_ptr_add_by_offset(const lh_byte_t, lh_draw_target_get_pixels(self),
                                lh_draw_target_get_offset(self, x, y));
}

lh_u32_t
lh_draw_target_get_color(const lh_draw_target_t *self, lh_math_scalar_t x, lh_math_scalar_t y)
{
    return lh_draw_color_unpack(lh_draw_target_get_pixel(self, x, y));
}

lh_void
lh_draw_target_fill_span(lh_draw_target_t *self, lh_math_scalar_t x, lh_math_scalar_t y,
                         lh_math_scalar_t width, lh_u32_t color)
{
    lh_byte_t pattern[LH_DRAW_COLOR_PACKED_SIZE];
    lh_draw_color_pack(color, pattern);
    lh_memory_set_pattern(lh_draw_target_get_pixel_mut(self, x, y),
                          lh_cast_static(lh_usize_t, width) * LH_DRAW_COLOR_PACKED_SIZE, pattern,
                          LH_DRAW_COLOR_PACKED_SIZE);
}

lh_void
lh_draw_target_blend_span(lh_draw_target_t *self, lh_math_scalar_t x, lh_math_scalar_t y,
                          lh_math_scalar_t width, lh_u32_t color)
{
    /* The row's first pixel once, then one pixel further per step: a span's
       pixels are neighbours in the buffer, and asking the target for the
       address of each of them again costs a multiply and a reload of the
       stride per pixel. */
    lh_byte_t *pixel = lh_draw_target_get_pixel_mut(self, x, y);
    for (lh_math_scalar_t i = 0; i < width; ++i)
    {
        lh_draw_color_pack(lh_draw_color_blend_over(lh_draw_color_unpack(pixel), color), pixel);
        pixel = lh_ptr_add_by_offset(lh_byte_t, pixel, LH_DRAW_COLOR_PACKED_SIZE);
    }
}

lh_void
lh_draw_target_fill_rect(lh_draw_target_t *self, const lh_math_rect_t *rect, lh_u32_t color)
{
    const lh_u8_t alpha = lh_draw_color_get_alpha(color);
    lh_return_if(lh_math_eq(alpha, 0U));
    lh_math_rect_t bounds;
    lh_draw_target_get_bounds(self, lh_addr_of(bounds));
    lh_math_rect_t cut;
    lh_return_ifn(lh_math_rect_try_get_intersection(rect, lh_addr_of(bounds), lh_addr_of(cut)));

    const lh_math_scalar_t x = lh_math_rect_get_x(lh_addr_of(cut));
    const lh_math_scalar_t width = lh_math_rect_get_width(lh_addr_of(cut));
    const lh_math_scalar_t top = lh_math_rect_get_y(lh_addr_of(cut));
    const lh_math_scalar_t bottom = top + lh_math_rect_get_height(lh_addr_of(cut));
    for (lh_math_scalar_t y = top; y < bottom; ++y)
    {
        if (lh_math_eq(alpha, LH_DRAW_COLOR_OPAQUE))
        {
            lh_draw_target_fill_span(self, x, y, width, color);
        }
        else
        {
            lh_draw_target_blend_span(self, x, y, width, color);
        }
    }
}
