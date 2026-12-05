/**
 * @file target.h
 * @brief A pixel buffer in memory, and the reference rasterizer into it:
 *        ::lh_draw_target_t.
 *
 * The target is rows of pixels, each pixel four bytes R, G, B, A
 * (lh/core/draw/color.h), the same on every CPU. Rows may be padded: the
 * stride is the distance in bytes from one row to the next.
 *
 * Filling a rectangle here is the reference every other backend is checked
 * against: an opaque colour writes its bytes, a transparent one changes
 * nothing, anything between blends over the pixel
 * (::lh_draw_color_blend_over). Integers only, so the result is the same
 * bytes everywhere. Plugged under the machine through
 * lh/core/draw/target/backend.h.
 *
 * The target owns nothing: the pixels are the caller's (a static array, a
 * frame buffer, an allocation) and must outlive it. Showing them on a screen
 * is not the target's business but the host's (lh/os).
 */

#ifndef LH_DRAW_TARGET_H
#define LH_DRAW_TARGET_H

#include <lh/core/draw/color.h>
#include <lh/core/draw/target/fields.h>
#include <lh/core/math/rect.h>

/**
 * @struct lh_draw_target
 * @brief One pixel buffer in memory.
 */
struct lh_draw_target
{
    /** Members: ::lh_draw_target_fields. */
    lh_draw_target_fields(lh_byte_t, lh_math_size_t, lh_usize_t);
};

/** @copybrief lh_draw_target */
typedef struct lh_draw_target lh_draw_target_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The first byte of the top row. */
const lh_byte_t *
lh_draw_target_get_pixels(const lh_draw_target_t *self);

/** @brief The first byte of the top row, to write pixels. */
lh_byte_t *
lh_draw_target_get_pixels_mut(lh_draw_target_t *self);

/** @brief Store the first byte of the top row; it is not owned. */
lh_void
lh_draw_target_set_pixels(lh_draw_target_t *self, lh_byte_t *pixels);

/** @brief Width and height in pixels. */
const lh_math_size_t *
lh_draw_target_get_size(const lh_draw_target_t *self);

/** @brief Width and height in pixels, to change in place. */
lh_math_size_t *
lh_draw_target_get_size_mut(lh_draw_target_t *self);

/** @brief Bytes from one row to the next. */
lh_usize_t
lh_draw_target_get_stride(const lh_draw_target_t *self);

/** @brief Store the bytes from one row to the next. */
lh_void
lh_draw_target_set_stride(lh_draw_target_t *self, lh_usize_t stride);

/**
 * @brief Describe a buffer of @p width by @p height pixels at @p pixels.
 *
 * @param self   Target to set up.
 * @param pixels First byte of the top row; at least @p stride times
 *               @p height bytes. Not owned.
 * @param width  Pixels per row; not negative.
 * @param height Rows; not negative.
 * @param stride Bytes from one row to the next; at least @p width times
 *               ::LH_DRAW_COLOR_PACKED_SIZE.
 */
lh_void
lh_draw_target_init(lh_draw_target_t *self, lh_byte_t *pixels, lh_math_scalar_t width,
                    lh_math_scalar_t height, lh_usize_t stride);

/** @brief The whole buffer as a rectangle: `(0, 0, width, height)`. */
lh_void
lh_draw_target_get_bounds(const lh_draw_target_t *self, lh_math_rect_t *out);

/**
 * @brief Bytes from the first pixel to the pixel at (@p x, @p y):
 *        `y * stride + x * ::LH_DRAW_COLOR_PACKED_SIZE`.
 *
 * The fast form: the point is not checked; it must not be negative.
 */
lh_usize_t
lh_draw_target_get_offset(const lh_draw_target_t *self, lh_math_scalar_t x, lh_math_scalar_t y);

/**
 * @brief The four bytes of the pixel at (@p x, @p y).
 *
 * The fast form: the point is not checked. It must lie inside
 * ::lh_draw_target_get_bounds.
 */
const lh_byte_t *
lh_draw_target_get_pixel(const lh_draw_target_t *self, lh_math_scalar_t x, lh_math_scalar_t y);

/** @brief ::lh_draw_target_get_pixel, to write; the point is not checked either. */
lh_byte_t *
lh_draw_target_get_pixel_mut(lh_draw_target_t *self, lh_math_scalar_t x, lh_math_scalar_t y);

/** @brief The colour of the pixel at (@p x, @p y); the point is not checked. */
lh_u32_t
lh_draw_target_get_color(const lh_draw_target_t *self, lh_math_scalar_t x, lh_math_scalar_t y);

/**
 * @brief Write @p color over @p width pixels from (@p x, @p y) to the right.
 *
 * The fast form: the span is not checked and must lie inside the bounds.
 * The bytes are written as they are, alpha included (no blend).
 */
lh_void
lh_draw_target_fill_span(lh_draw_target_t *self, lh_math_scalar_t x, lh_math_scalar_t y,
                         lh_math_scalar_t width, lh_u32_t color);

/**
 * @brief Blend @p color over @p width pixels from (@p x, @p y) to the right
 *        (::lh_draw_span_blend).
 *
 * The fast form: the span is not checked and must lie inside the bounds. A
 * width of 0 or less draws nothing.
 */
lh_void
lh_draw_target_blend_span(lh_draw_target_t *self, lh_math_scalar_t x, lh_math_scalar_t y,
                          lh_math_scalar_t width, lh_u32_t color);

/**
 * @brief Fill @p rect with @p color, cut to the bounds.
 *
 * An opaque @p color writes its bytes (::lh_draw_target_fill_span), a
 * transparent one changes nothing, anything between blends
 * (::lh_draw_target_blend_span). Any rectangle is accepted: what lies
 * outside the buffer is not drawn.
 */
lh_void
lh_draw_target_fill_rect(lh_draw_target_t *self, const lh_math_rect_t *rect, lh_u32_t color);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_TARGET_H */
