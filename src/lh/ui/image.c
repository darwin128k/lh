/** @file image.c @brief Accessors for borrowed UI image resources. */

#include <lh/ui/image.h>

#include <lh/core/pixel/span.h>
#include <lh/core/null.h>

lh_u16_t
lh_ui_image_get_width(const lh_ui_image_t *self)
{
    return self->width;
}

lh_u16_t
lh_ui_image_get_height(const lh_ui_image_t *self)
{
    return self->height;
}

const lh_u32_t *
lh_ui_image_get_pixels(const lh_ui_image_t *self)
{
    return self->pixels;
}

lh_bool_t
lh_ui_image_is_opaque(const lh_ui_image_t *self)
{
    return self->opaque;
}

void
lh_ui_image_set_width(lh_ui_image_t *self, lh_u16_t width)
{
    self->width = width;
}

void
lh_ui_image_set_height(lh_ui_image_t *self, lh_u16_t height)
{
    self->height = height;
}

void
lh_ui_image_set_pixels(lh_ui_image_t *self, const lh_u32_t *pixels)
{
    self->pixels = pixels;
}

void
lh_ui_image_set_opaque(lh_ui_image_t *self, lh_bool_t opaque)
{
    self->opaque = opaque;
}

void
lh_ui_image_init(lh_ui_image_t *self, lh_u16_t width, lh_u16_t height, const lh_u32_t *pixels)
{
    lh_ui_image_set_width(self, width);
    lh_ui_image_set_height(self, height);
    lh_ui_image_set_pixels(self, pixels);
    lh_ui_image_set_opaque(self, lh_bool_false);
}

void
lh_ui_image_detect_opaque(lh_ui_image_t *self)
{
    const lh_u32_t *pixels = lh_ui_image_get_pixels(self);

    lh_ui_image_set_opaque(self,
                           !lh_null_eq(pixels) &&
                               lh_pixel_span_is_opaque_rgba(
                                   pixels, lh_cast_static(lh_usize_t, lh_ui_image_get_width(self)) *
                                               lh_ui_image_get_height(self)));
}
