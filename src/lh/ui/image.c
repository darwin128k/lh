/** @file image.c @brief Accessors for borrowed UI image resources. */

#include <lh/ui/image.h>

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

void
lh_ui_image_init(lh_ui_image_t *self, lh_u16_t width, lh_u16_t height, const lh_u32_t *pixels)
{
    self->width = width;
    self->height = height;
    self->pixels = pixels;
}
