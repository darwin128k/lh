/**
 * @file image.c
 * @brief A non-owning packed RGBA image.
 */

#include <lh/core/draw/image.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/interval.h>
#include <lh/core/util/return.h>

const lh_byte_t *
lh_draw_image_get_pixels(const lh_draw_image_t *self)
{
    lh_assert_runtime_ref(self);
    return self->pixels;
}

lh_void
lh_draw_image_set_pixels(lh_draw_image_t *self, const lh_byte_t *pixels)
{
    lh_assert_runtime_ref(self);
    self->pixels = pixels;
}

lh_u32_t
lh_draw_image_get_width(const lh_draw_image_t *self)
{
    lh_assert_runtime_ref(self);
    return self->width;
}

lh_void
lh_draw_image_set_width(lh_draw_image_t *self, lh_u32_t width)
{
    lh_assert_runtime_ref(self);
    self->width = width;
}

lh_u32_t
lh_draw_image_get_height(const lh_draw_image_t *self)
{
    lh_assert_runtime_ref(self);
    return self->height;
}

lh_void
lh_draw_image_set_height(lh_draw_image_t *self, lh_u32_t height)
{
    lh_assert_runtime_ref(self);
    self->height = height;
}

lh_usize_t
lh_draw_image_get_stride(const lh_draw_image_t *self)
{
    lh_assert_runtime_ref(self);
    return self->stride;
}

lh_void
lh_draw_image_set_stride(lh_draw_image_t *self, lh_usize_t stride)
{
    lh_assert_runtime_ref(self);
    self->stride = stride;
}

lh_void
lh_draw_image_init(lh_draw_image_t *self, const lh_byte_t *pixels, lh_u32_t width, lh_u32_t height,
                   lh_usize_t stride)
{
    lh_draw_image_set_pixels(self, pixels);
    lh_draw_image_set_width(self, width);
    lh_draw_image_set_height(self, height);
    lh_draw_image_set_stride(self, stride);
}

lh_bool_t
lh_draw_image_try_byte_size(lh_u32_t width, lh_u32_t height, lh_usize_t *out_bytes)
{
    lh_return_if(lh_null_eq(out_bytes), lh_bool_false);
    lh_return_if(lh_interval_closed_is_mul_overflow(width, height, 0U, LH_USIZE_T_MAX),
                 lh_bool_false);
    const lh_usize_t pixels = lh_cast_static(lh_usize_t, width) * height;
    lh_return_if(lh_interval_closed_is_mul_overflow(pixels, 4U, 0U, LH_USIZE_T_MAX),
                 lh_bool_false);
    *out_bytes = pixels * 4U;
    return lh_bool_true;
}
