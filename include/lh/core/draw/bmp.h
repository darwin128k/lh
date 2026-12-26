/**
 * @file bmp.h
 * @brief Non-owning Windows BMP (24-bit BGR and 32-bit BGRA) probe and RGBA decoder.
 */

#ifndef LH_DRAW_BMP_H
#define LH_DRAW_BMP_H

#include <lh/core/bool.h>
#include <lh/core/byte/ptr.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/size.h>

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Read an unsigned 16-bit little-endian integer from @p p. */
lh_u16_t
lh_draw_bmp_read_le16(const lh_byte_t *p);

/** @brief Read an unsigned 32-bit little-endian integer from @p p. */
lh_u32_t
lh_draw_bmp_read_le32(const lh_byte_t *p);

/** @brief Parse and validate BMP file + DIB headers into dimensions, orientation, bpp, and pixel offset. */
lh_bool_t
lh_draw_bmp_parse_header(const lh_byte_t *data, lh_usize_t size, lh_u32_t *out_width,
                         lh_u32_t *out_height, lh_bool_t *out_top_down, lh_u16_t *out_bpp,
                         lh_usize_t *out_pixel_offset);

/**
 * @brief Read and validate a BMP header without decoding pixels.
 *
 * Accepts 24-bit BGR and 32-bit BGRA uncompressed (`BI_RGB` or `BI_BITFIELDS`
 * for 32-bit) images. Writes width and height on success; untouched on failure.
 */
lh_bool_t
lh_draw_bmp_try_probe(const lh_byte_t *data, lh_usize_t size, lh_u32_t *out_width,
                      lh_u32_t *out_height);

/**
 * @brief Decode a BMP byte stream into caller-owned top-down straight-alpha RGBA8888.
 *
 * @p out_rgba must hold at least `width * height * 4` bytes.
 * @return ::lh_bool_true on success, ::lh_bool_false on invalid header,
 *         unsupported format, truncated input, or insufficient @p out_capacity.
 */
lh_bool_t
lh_draw_bmp_try_decode(const lh_byte_t *data, lh_usize_t size, lh_byte_t *out_rgba,
                       lh_usize_t out_capacity, lh_u32_t *out_width, lh_u32_t *out_height);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_BMP_H */
