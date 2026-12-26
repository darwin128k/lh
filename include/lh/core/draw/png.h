/**
 * @file png.h
 * @brief Non-owning PNG decoder into straight-alpha RGBA8888 built on LH DEFLATE and CRC-32.
 */

#ifndef LH_DRAW_PNG_H
#define LH_DRAW_PNG_H

#include <lh/core/bool.h>
#include <lh/core/byte/ptr.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/size.h>

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Read an unsigned 32-bit big-endian integer from @p p. */
lh_u32_t
lh_draw_png_read_be32(const lh_byte_t *p);

/** @brief Compare a 4-byte PNG chunk tag against @p c0..@p c3. */
lh_bool_t
lh_draw_png_tag_equals(const lh_byte_t *tag, lh_byte_t c0, lh_byte_t c1, lh_byte_t c2,
                       lh_byte_t c3);

/** @brief Channel count for PNG @p color_type (`0`,`2`,`3`,`4`,`6`), or `0` if unsupported. */
lh_usize_t
lh_draw_png_channels(lh_byte_t color_type);

/** @brief Validate PNG signature and parse `IHDR` chunk (with CRC-32 check). */
lh_bool_t
lh_draw_png_parse_ihdr(const lh_byte_t *data, lh_usize_t size, lh_u32_t *out_width,
                       lh_u32_t *out_height, lh_byte_t *out_color_type);

/** @brief Convert one unfiltered PNG scanline into straight-alpha RGBA8888 pixels. */
lh_void
lh_draw_png_row_to_rgba(const lh_byte_t *row, lh_byte_t *dst, lh_u32_t width,
                        lh_byte_t color_type, const lh_byte_t *palette, lh_usize_t palette_len,
                        const lh_byte_t *trns, lh_usize_t trns_len);

/**
 * @brief Read and validate a PNG signature and IHDR chunk without decoding pixels.
 *
 * Accepts 8-bit grayscale, RGB, indexed (`PLTE`), grayscale+alpha, and RGBA
 * non-interlaced PNGs. Writes width and height on success; untouched on failure.
 */
lh_bool_t
lh_draw_png_try_probe(const lh_byte_t *data, lh_usize_t size, lh_u32_t *out_width,
                      lh_u32_t *out_height);

/** @brief Paeth predictor used by PNG scanline filter 4. */
lh_byte_t
lh_draw_png_paeth(lh_byte_t a, lh_byte_t b, lh_byte_t c);

/**
 * @brief Reverse one PNG scanline filter (`0`..`4`) in place over @p row.
 *
 * @param filter   Filter byte (`0` None, `1` Sub, `2` Up, `3` Average, `4` Paeth).
 * @param row      Scanline bytes of length @p row_bytes, modified in place.
 * @param prev_row Previous decoded scanline of length @p row_bytes, or ::lh_null for row 0.
 * @param row_bytes Byte length of one scanline excluding the filter byte.
 * @param bpp      Bytes per pixel (`1`..`4`).
 * @return ::lh_bool_true on valid filter type, ::lh_bool_false otherwise.
 */
lh_bool_t
lh_draw_png_try_unfilter_row(lh_byte_t filter, lh_byte_t *row, const lh_byte_t *prev_row,
                             lh_usize_t row_bytes, lh_usize_t bpp);

/**
 * @brief Decode a PNG byte stream into caller-owned straight-alpha RGBA8888.
 *
 * Verifies chunk CRC-32s via ::lh_hash_crc32_update, decompresses `IDAT` zlib
 * streams via ::lh_compress_deflate_try_decode, unfilters scanlines, and
 * writes `width * height * 4` bytes into @p out_rgba.
 */
lh_bool_t
lh_draw_png_try_decode(const lh_byte_t *data, lh_usize_t size, lh_byte_t *out_rgba,
                       lh_usize_t out_capacity, lh_u32_t *out_width, lh_u32_t *out_height);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_PNG_H */
