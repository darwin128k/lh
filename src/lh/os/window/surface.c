/**
 * @file surface.c
 * @brief Implementation of `lh/os/window/surface.h`.
 */

#include <lh/os/window/surface.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

const lh_byte_t *
lh_os_window_surface_get_pixels(const lh_os_window_surface_t *self)
{
    lh_assert_runtime_ref(self);
    return self->pixels;
}

lh_void
lh_os_window_surface_set_pixels(lh_os_window_surface_t *self, const lh_byte_t *pixels)
{
    lh_assert_runtime_ref(self);
    self->pixels = pixels;
}

lh_u32_t
lh_os_window_surface_get_width(const lh_os_window_surface_t *self)
{
    lh_assert_runtime_ref(self);
    return self->width;
}

lh_void
lh_os_window_surface_set_width(lh_os_window_surface_t *self, lh_u32_t width)
{
    lh_assert_runtime_ref(self);
    self->width = width;
}

lh_u32_t
lh_os_window_surface_get_height(const lh_os_window_surface_t *self)
{
    lh_assert_runtime_ref(self);
    return self->height;
}

lh_void
lh_os_window_surface_set_height(lh_os_window_surface_t *self, lh_u32_t height)
{
    lh_assert_runtime_ref(self);
    self->height = height;
}

lh_usize_t
lh_os_window_surface_get_stride(const lh_os_window_surface_t *self)
{
    lh_assert_runtime_ref(self);
    return self->stride;
}

lh_void
lh_os_window_surface_set_stride(lh_os_window_surface_t *self, lh_usize_t stride)
{
    lh_assert_runtime_ref(self);
    self->stride = stride;
}

lh_void
lh_os_window_surface_init(lh_os_window_surface_t *self, const lh_byte_t *pixels, lh_u32_t width,
                          lh_u32_t height, lh_usize_t stride)
{
    lh_os_window_surface_set_pixels(self, pixels);
    lh_os_window_surface_set_width(self, width);
    lh_os_window_surface_set_height(self, height);
    lh_os_window_surface_set_stride(self, stride);
}

lh_bool_t
lh_os_window_surface_is_valid(const lh_os_window_surface_t *self)
{
    lh_return_if(lh_null_eq(self) || lh_null_eq(lh_os_window_surface_get_pixels(self)),
                 lh_bool_false);
    const lh_u32_t width = lh_os_window_surface_get_width(self);

    return lh_type_cast(lh_bool_t, width != 0U && lh_os_window_surface_get_height(self) != 0U &&
                                       lh_os_window_surface_get_stride(self) / 4U >= width);
}
