/**
 * @file color.h
 * @brief One colour of the drawing format: `0xRRGGBBAA` in an ::lh_u32_t.
 *
 * Commands carry a colour as one 32-bit value, red in the top byte and
 * alpha in the bottom one (lh/core/draw/command.h). In a pixel buffer
 * (lh/core/draw/target.h) a colour is four bytes in the order R, G, B, A,
 * whatever the CPU's byte order, so a frame drawn on a PC and on a 68000 is
 * the same bytes.
 *
 * Alpha is straight, not premultiplied: `0xFF` covers, `0x00` leaves the
 * pixel as it was. ::lh_draw_color_blend_over is the one blend of the
 * reference rasterizer, in integers only.
 */

#ifndef LH_DRAW_COLOR_H
#define LH_DRAW_COLOR_H

#include <lh/core/bool.h>
#include <lh/core/byte/ptr.h>
#include <lh/core/compiler/extern/c.h>

/**
 * @def LH_DRAW_COLOR_PACKED_SIZE
 * @brief Bytes of one colour in a pixel buffer: R, G, B, A.
 */
#define LH_DRAW_COLOR_PACKED_SIZE 4U

/**
 * @def LH_DRAW_COLOR_OPAQUE
 * @brief The alpha that covers completely.
 */
#define LH_DRAW_COLOR_OPAQUE 0xFFU

/**
 * @def LH_DRAW_COLOR_HALF_OPAQUE
 * @brief The alpha from which a colour covers more than it lets through.
 */
#define LH_DRAW_COLOR_HALF_OPAQUE 0x80U

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The red channel of @p color, `0..255`. */
lh_u8_t
lh_draw_color_get_red(lh_u32_t color);

/** @brief The green channel of @p color, `0..255`. */
lh_u8_t
lh_draw_color_get_green(lh_u32_t color);

/** @brief The blue channel of @p color, `0..255`. */
lh_u8_t
lh_draw_color_get_blue(lh_u32_t color);

/** @brief The alpha of @p color, `0..255`; ::LH_DRAW_COLOR_OPAQUE covers. */
lh_u8_t
lh_draw_color_get_alpha(lh_u32_t color);

/** @brief The colour `0xRRGGBBAA` of four channels. */
lh_u32_t
lh_draw_color_from_channels(lh_u8_t red, lh_u8_t green, lh_u8_t blue, lh_u8_t alpha);

/**
 * @brief Write @p color into @p out as R, G, B, A.
 *
 * @param color Colour to store.
 * @param out   Destination for exactly ::LH_DRAW_COLOR_PACKED_SIZE bytes.
 */
lh_void
lh_draw_color_pack(lh_u32_t color, lh_byte_ptr out);

/**
 * @brief Read a colour written by ::lh_draw_color_pack.
 *
 * @param in Source of exactly ::LH_DRAW_COLOR_PACKED_SIZE bytes.
 * @return The colour `0xRRGGBBAA`.
 */
lh_u32_t
lh_draw_color_unpack(const lh_byte_ptr in);

/**
 * @brief Mix two channels with independent integer weights, rounding to nearest.
 *
 * Computes (src * src_weight + dst * dst_weight) / (src_weight + dst_weight).
 * At least one weight must be nonzero. The result is a channel in 0..255.
 */
lh_u8_t
lh_draw_color_mix_weighted_channel(lh_u8_t src, lh_u8_t dst, lh_u16_t src_weight,
                                   lh_u16_t dst_weight);

/**
 * @brief Mix a source channel over an opaque destination, rounded to nearest.
 *
 * Equivalent to ::lh_draw_color_mix_weighted_channel with @p alpha and
 * 255 - @p alpha. Returns @p src for alpha 255, @p dst for alpha 0.
 */
lh_u8_t
lh_draw_color_mix_channel(lh_u8_t src, lh_u8_t dst, lh_u8_t alpha);

/**
 * @brief True when @p a and @p b have the same red, green and blue; alpha is
 *        not compared (as ::lh_draw_color_get_distance does not count it).
 *
 * The plain comparison that answers what a distance of 0 does, without the
 * multiplies.
 */
lh_bool_t
lh_draw_color_is_same_rgb(lh_u32_t a, lh_u32_t b);

/**
 * @brief How far apart @p a and @p b look: the sum of the squared
 *        differences of red, green and blue. Alpha is not counted.
 *
 * @return `0` for the same colour, at most `3 * 255 * 255`.
 */
lh_u32_t
lh_draw_color_get_distance(lh_u32_t a, lh_u32_t b);

/**
 * @brief True when @p color covers at least as much as it lets through:
 *        alpha of ::LH_DRAW_COLOR_HALF_OPAQUE or more.
 *
 * Where pixels cannot blend (a palette of indices, one bit of transparency),
 * a colour that passes is drawn opaque and one that fails is not drawn.
 */
lh_bool_t
lh_draw_color_is_mostly_opaque(lh_u32_t color);

/**
 * @brief True when @p color covers every pixel it is drawn on: alpha of
 *        ::LH_DRAW_COLOR_OPAQUE.
 *
 * What an opaque colour covers cannot be seen under it, whatever was there
 * before — the one test that says a fill hides what lies beneath it
 * (lh/core/draw/occlusion.h).
 */
lh_bool_t
lh_draw_color_is_opaque(lh_u32_t color);

/**
 * @brief @p src drawn over @p dst (source-over, straight alpha).
 *
 * Integer coverage weights are src_a * 255 and dst_a * (255 - src_a).
 * RGB is normalized by their unrounded sum, and output alpha is that sum
 * divided by 255, all rounded to nearest. A transparent source preserves
 * the destination bytes; a transparent destination preserves the source RGB.
 * Opaque destinations retain the division-free 16-bit lane fast path.
 * ::lh_draw_span_blend applies the same contract to consecutive pixels.
 *
 * @return The blended colour `0xRRGGBBAA`.
 */
lh_u32_t
lh_draw_color_blend_over(lh_u32_t dst, lh_u32_t src);

/**
 * @brief @p color with its red, green and blue multiplied by its alpha, rounded to
 *        nearest: the form window systems mix a translucent window in.
 *
 * Opaque colours come back as they are, transparent ones as zero.
 */
lh_u32_t
lh_draw_color_premultiply(lh_u32_t color);

/**
 * @brief Convert full-range ITU-R BT.601 YCbCr (`0..255`) to opaque `0xRRGGBBAA`.
 */
lh_u32_t
lh_draw_color_from_ycbcr(lh_u8_t y, lh_u8_t cb, lh_u8_t cr);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_COLOR_H */
