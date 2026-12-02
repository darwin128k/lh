/** @file image_resource.h @brief A packed RGBA image with an explicit UI resource ID. */
#ifndef LH_UI_IMAGE_RESOURCE_H
#define LH_UI_IMAGE_RESOURCE_H

#include <lh/ui/image.h>

/** @brief Borrowed pixels in the same 0xRRGGBBAA format as ::lh_ui_image_t. */
typedef struct lh_ui_image_resource
{
    lh_u16_t id;
    lh_u16_t width;
    lh_u16_t height;
    const lh_u32_t *pixels;
} lh_ui_image_resource_t;

#endif
