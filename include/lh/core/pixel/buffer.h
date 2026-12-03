/**
 * @file buffer.h
 * @brief ::lh_pixel_buffer_t — a view of rows of `0xAARRGGBB` pixels.
 *
 * Where a picture is drawn: the first pixel, how many pixels a row holds and how
 * many rows there are, and how many words from one row to the next. The buffer
 * owns nothing; the memory is whoever made it -- a window's surface, an image, a
 * part of a larger picture. A painter draws into it, a window shows it, so the
 * application draws the same way whatever shows its pixels.
 */

#ifndef LH_PIXEL_BUFFER_H
#define LH_PIXEL_BUFFER_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/pixel/buffer/fields.h>

/**
 * @struct lh_pixel_buffer
 * @brief A view of rows of `0xAARRGGBB` pixels.
 */
struct lh_pixel_buffer
{
    /** Members: ::lh_pixel_buffer_fields. */
    lh_pixel_buffer_fields(lh_u32_t *, int);
};
/** @copybrief lh_pixel_buffer */
typedef struct lh_pixel_buffer lh_pixel_buffer_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The first pixel of the first row, read-only. @param self Not checked. */
const lh_u32_t *
lh_pixel_buffer_get_pixels(const lh_pixel_buffer_t *self);

/** @brief The first pixel of the first row, to draw into. @param self Not checked. */
lh_u32_t *
lh_pixel_buffer_get_pixels_mut(const lh_pixel_buffer_t *self);

/** @brief Store @p pixels as the first pixel. @param self Not checked. */
void
lh_pixel_buffer_set_pixels(lh_pixel_buffer_t *self, lh_u32_t *pixels);

/** @brief Pixels in a row. @param self Not checked. */
int
lh_pixel_buffer_get_width(const lh_pixel_buffer_t *self);

/** @brief Store @p width as the pixels in a row. @param self Not checked. */
void
lh_pixel_buffer_set_width(lh_pixel_buffer_t *self, int width);

/** @brief Rows. @param self Not checked. */
int
lh_pixel_buffer_get_height(const lh_pixel_buffer_t *self);

/** @brief Store @p height as the rows. @param self Not checked. */
void
lh_pixel_buffer_set_height(lh_pixel_buffer_t *self, int height);

/** @brief Pixels from the start of one row to the start of the next. @param self Not checked. */
int
lh_pixel_buffer_get_stride(const lh_pixel_buffer_t *self);

/** @brief Store @p stride as the pixels from one row to the next. @param self Not checked. */
void
lh_pixel_buffer_set_stride(lh_pixel_buffer_t *self, int stride);

/**
 * @brief Whether the buffer shows no pixel: no memory, or no width or no height.
 * @param self Not checked.
 */
lh_bool_t
lh_pixel_buffer_is_empty(const lh_pixel_buffer_t *self);

/**
 * @brief Set the view: @p height rows of @p width pixels from @p pixels, @p stride
 *        pixels apart. Stores what it is given (a stride below the width is the
 *        caller's to avoid).
 * @param self   Not checked.
 * @param pixels The first pixel, or ::lh_null for no pixels.
 * @param width  Pixels in a row.
 * @param height Rows.
 * @param stride Pixels from one row to the next.
 */
void
lh_pixel_buffer_init(lh_pixel_buffer_t *self, lh_u32_t *pixels, int width, int height, int stride);

LH_COMPILER_EXTERN_C_END

#endif /* LH_PIXEL_BUFFER_H */
