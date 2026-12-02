/**
 * @file image.h
 * @brief ::lh_ui_image_t — borrowed packed RGBA pixels for painter resources.
 *
 * The image does not own its pixels: the caller keeps them alive while a
 * painter's table holds the image. ::lh_ui_image_init only stores what it is
 * given, the image not taken for opaque. ::lh_ui_image_detect_opaque looks at the
 * pixels once and remembers whether every one is opaque, so a painter can lay such
 * an image by stores alone instead of looking at each pixel's alpha on every frame;
 * the caller calls it again after changing the pixels.
 */

#ifndef LH_UI_IMAGE_H
#define LH_UI_IMAGE_H

#include <lh/core/bool.h>
#include <lh/ui/image/fields.h>
#include <lh/core/compiler/extern/c.h>

typedef struct lh_ui_image
{
    lh_ui_image_fields(lh_u16_t, lh_u16_t, const lh_u32_t *, lh_bool_t);
} lh_ui_image_t;

LH_COMPILER_EXTERN_C_BEGIN

lh_u16_t
lh_ui_image_get_width(const lh_ui_image_t *self);

lh_u16_t
lh_ui_image_get_height(const lh_ui_image_t *self);

const lh_u32_t *
lh_ui_image_get_pixels(const lh_ui_image_t *self);

/**
 * @brief Whether every pixel of the image was opaque when it was last looked at
 *        (::lh_ui_image_detect_opaque) or said to be (::lh_ui_image_set_opaque).
 *
 * @param self Not checked.
 * @return The stored flag; nothing is looked at again.
 */
lh_bool_t
lh_ui_image_is_opaque(const lh_ui_image_t *self);

/** @brief Store @p width as the width of the image. @param self Not ::lh_null. */
void
lh_ui_image_set_width(lh_ui_image_t *self, lh_u16_t width);

/** @brief Store @p height as the height of the image. @param self Not ::lh_null. */
void
lh_ui_image_set_height(lh_ui_image_t *self, lh_u16_t height);

/** @brief Store @p pixels as the pixels of the image. @param self Not ::lh_null. */
void
lh_ui_image_set_pixels(lh_ui_image_t *self, const lh_u32_t *pixels);

/**
 * @brief Store whether every pixel of the image is opaque, without looking at them.
 *
 * A caller that knows (a decoder that saw no alpha channel) may say so; a wrong
 * ::lh_bool_true makes a painter store translucent pixels as they are.
 *
 * @param self   Not checked.
 * @param opaque The flag.
 */
void
lh_ui_image_set_opaque(lh_ui_image_t *self, lh_bool_t opaque);

/**
 * @brief Bind tightly packed `0xRRGGBBAA` pixels: store the size and the pointer,
 *        and the image as not opaque. The pixels are not looked at
 *        (::lh_ui_image_detect_opaque does that).
 *
 * @param self   Not checked.
 * @param width  Pixels in a row.
 * @param height Rows.
 * @param pixels @p width * @p height colours, or ::lh_null for no image yet; the
 *               caller keeps them alive.
 */
void
lh_ui_image_init(lh_ui_image_t *self, lh_u16_t width, lh_u16_t height, const lh_u32_t *pixels);

/**
 * @brief Look at every pixel of the image once and store whether all are opaque
 *        (::lh_pixel_span_is_opaque_rgba).
 *
 * Called by the owner of the pixels after binding them and after changing them; a
 * painter then lays an opaque image by stores alone. An image with no pixels is not
 * opaque.
 *
 * @param self Not checked; its size and pixels are the ones bound.
 */
void
lh_ui_image_detect_opaque(lh_ui_image_t *self);

LH_COMPILER_EXTERN_C_END

#endif
