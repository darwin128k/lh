/**
 * @file buffer.c
 * @brief Implementation of `lh/core/pixel/buffer.h`.
 */

#include <lh/core/pixel/buffer.h>

#include <lh/core/null.h>

const lh_u32_t *
lh_pixel_buffer_get_pixels(const lh_pixel_buffer_t *self)
{
    return self->pixels;
}

lh_u32_t *
lh_pixel_buffer_get_pixels_mut(const lh_pixel_buffer_t *self)
{
    return self->pixels;
}

void
lh_pixel_buffer_set_pixels(lh_pixel_buffer_t *self, lh_u32_t *pixels)
{
    self->pixels = pixels;
}

int
lh_pixel_buffer_get_width(const lh_pixel_buffer_t *self)
{
    return self->width;
}

void
lh_pixel_buffer_set_width(lh_pixel_buffer_t *self, int width)
{
    self->width = width;
}

int
lh_pixel_buffer_get_height(const lh_pixel_buffer_t *self)
{
    return self->height;
}

void
lh_pixel_buffer_set_height(lh_pixel_buffer_t *self, int height)
{
    self->height = height;
}

int
lh_pixel_buffer_get_stride(const lh_pixel_buffer_t *self)
{
    return self->stride;
}

void
lh_pixel_buffer_set_stride(lh_pixel_buffer_t *self, int stride)
{
    self->stride = stride;
}

lh_bool_t
lh_pixel_buffer_is_empty(const lh_pixel_buffer_t *self)
{
    return lh_null_eq(lh_pixel_buffer_get_pixels(self)) || lh_pixel_buffer_get_width(self) <= 0 ||
           lh_pixel_buffer_get_height(self) <= 0;
}

void
lh_pixel_buffer_init(lh_pixel_buffer_t *self, lh_u32_t *pixels, int width, int height, int stride)
{
    lh_pixel_buffer_set_pixels(self, pixels);
    lh_pixel_buffer_set_width(self, width);
    lh_pixel_buffer_set_height(self, height);
    lh_pixel_buffer_set_stride(self, stride);
}
