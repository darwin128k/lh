/**
 * @file image.h
 * @brief A non-owning packed RGBA image: ::lh_draw_image_t.
 */

#ifndef LH_DRAW_IMAGE_H
#define LH_DRAW_IMAGE_H

#include <lh/core/bool.h>
#include <lh/core/byte/ptr.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/draw/image/fields.h>
#include <lh/core/index/limits.h>
#include <lh/core/size.h>

/**
 * @struct lh_draw_image
 * @brief Top-down straight-alpha RGBA pixels and their layout.
 */
struct lh_draw_image
{
    /** Members: ::lh_draw_image_fields. */
    lh_draw_image_fields(const lh_byte_t *, lh_u32_t, lh_u32_t, lh_usize_t);
};

/** @copybrief lh_draw_image */
typedef struct lh_draw_image lh_draw_image_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The first byte of the image's non-owned pixel storage. */
const lh_byte_t *
lh_draw_image_get_pixels(const lh_draw_image_t *self);

/** @brief Store the first byte of the image's non-owned pixel storage. */
void
lh_draw_image_set_pixels(lh_draw_image_t *self, const lh_byte_t *pixels);

/** @brief The image width in pixels. */
lh_u32_t
lh_draw_image_get_width(const lh_draw_image_t *self);

/** @brief Store the image width in pixels. */
void
lh_draw_image_set_width(lh_draw_image_t *self, lh_u32_t width);

/** @brief The image height in pixels. */
lh_u32_t
lh_draw_image_get_height(const lh_draw_image_t *self);

/** @brief Store the image height in pixels. */
void
lh_draw_image_set_height(lh_draw_image_t *self, lh_u32_t height);

/** @brief The number of bytes from one image row to the next. */
lh_usize_t
lh_draw_image_get_stride(const lh_draw_image_t *self);

/** @brief Store the number of bytes from one image row to the next. */
void
lh_draw_image_set_stride(lh_draw_image_t *self, lh_usize_t stride);

/**
 * @brief Initialize @p self with a non-owning packed RGBA image.
 *
 * @param self   Image value to initialize.
 * @param pixels Top-down rows of four-byte straight-alpha RGBA pixels; copied
 *               only as a pointer and not owned.
 * @param width  Width in pixels.
 * @param height Height in pixels.
 * @param stride Bytes in each row, including any padding.
 */
void
lh_draw_image_init(lh_draw_image_t *self, const lh_byte_t *pixels, lh_u32_t width, lh_u32_t height,
                   lh_usize_t stride);

/**
 * @brief Compute packed RGBA8888 byte count `width * height * 4`, checking for overflow.
 * @return ::lh_bool_true on success (and writes @p out_bytes), ::lh_bool_false on overflow or null @p out_bytes.
 */
lh_bool_t
lh_draw_image_try_byte_size(lh_u32_t width, lh_u32_t height, lh_usize_t *out_bytes);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_IMAGE_H */
