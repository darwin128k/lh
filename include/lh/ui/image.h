/**
 * @file image.h
 * @brief ::lh_ui_image_t — borrowed packed RGBA pixels for painter resources.
 */

#ifndef LH_UI_IMAGE_H
#define LH_UI_IMAGE_H

#include <lh/core/numeric/fixed/types.h>
#include <lh/ui/image/fields.h>
#include <lh/core/compiler/extern/c.h>

typedef struct lh_ui_image
{
    lh_ui_image_fields(lh_u16_t, lh_u16_t, const lh_u32_t *);
} lh_ui_image_t;

LH_COMPILER_EXTERN_C_BEGIN

lh_u16_t
lh_ui_image_get_width(const lh_ui_image_t *self);

lh_u16_t
lh_ui_image_get_height(const lh_ui_image_t *self);

const lh_u32_t *
lh_ui_image_get_pixels(const lh_ui_image_t *self);

/** @brief Bind tightly packed 0xRRGGBBAA pixels; the caller keeps them alive. */
void
lh_ui_image_init(lh_ui_image_t *self, lh_u16_t width, lh_u16_t height, const lh_u32_t *pixels);

LH_COMPILER_EXTERN_C_END

#endif
