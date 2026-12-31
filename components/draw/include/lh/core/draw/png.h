/**
 * @file png.h
 * @brief PNG to straight-alpha RGBA8888 and back, built on LH DEFLATE and CRC-32.
 *
 * The decoder takes 8-bit non-interlaced PNGs of every colour type. The encoder
 * writes one kind, 8-bit RGBA without scanline filters, chunk by chunk into the
 * caller's buffer: a chunk is opened, its payload appended, and closed, which
 * fills in its length and CRC. No input or output is owned.
 */

#ifndef LH_DRAW_PNG_H
#define LH_DRAW_PNG_H

#include <lh/core/compress/deflate.h>
#include <lh/core/draw/image.h>

/** @brief Bytes of the signature every PNG starts with. */
#define LH_DRAW_PNG_SIGNATURE_SIZE 8U

/** @brief Bytes a chunk has beside its payload: length, tag and CRC-32. */
#define LH_DRAW_PNG_CHUNK_OVERHEAD 12U

/** @brief Payload bytes of the `IHDR` chunk. */
#define LH_DRAW_PNG_IHDR_SIZE 13U

/** @brief Bytes a zlib stream has beside its DEFLATE data: header and Adler-32. */
#define LH_DRAW_PNG_ZLIB_OVERHEAD 6U

LH_COMPILER_EXTERN_C_BEGIN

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
lh_draw_png_row_to_rgba(const lh_byte_t *row, lh_byte_t *dst, lh_u32_t width, lh_byte_t color_type,
                        const lh_byte_t *palette, lh_usize_t palette_len, const lh_byte_t *trns,
                        lh_usize_t trns_len);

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

/**
 * @brief Append @p size bytes to a PNG being written.
 *
 * @param data     Borrowed bytes; may be null when @p size is zero.
 * @param size     How many.
 * @param out      The caller's buffer of @p capacity bytes.
 * @param capacity Its size.
 * @param written  In/out count of bytes already in @p out.
 * @return ::lh_bool_true on success; ::lh_bool_false, with nothing changed, when
 *         the bytes do not fit.
 */
lh_bool_t
lh_draw_png_try_put_bytes(const lh_byte_t *data, lh_usize_t size, lh_byte_t *out,
                          lh_usize_t capacity, lh_usize_t *written);

/**
 * @brief Start a chunk: a length to be filled in later, and the tag @p c0..@p c3.
 *
 * The payload is whatever is appended until ::lh_draw_png_try_end_chunk.
 *
 * @param begin Receives where the chunk starts in @p out.
 * @return ::lh_bool_true on success, ::lh_bool_false when it does not fit.
 */
lh_bool_t
lh_draw_png_try_begin_chunk(lh_byte_t c0, lh_byte_t c1, lh_byte_t c2, lh_byte_t c3, lh_byte_t *out,
                            lh_usize_t capacity, lh_usize_t *written, lh_usize_t *begin);

/**
 * @brief Finish the chunk started at @p begin: its length, and the CRC-32 of its
 *        tag and payload.
 *
 * @return ::lh_bool_true on success; ::lh_bool_false when the CRC does not fit or
 *         the payload is longer than PNG allows (2^31 - 1 bytes).
 */
lh_bool_t
lh_draw_png_try_end_chunk(lh_usize_t begin, lh_byte_t *out, lh_usize_t capacity,
                          lh_usize_t *written);

/**
 * @brief The largest PNG ::lh_draw_png_try_encode writes for @p width by @p height
 *        pixels; a buffer of this size always suffices.
 *
 * @param bound Receives the size on success; not null.
 * @return ::lh_bool_true on success, ::lh_bool_false when the size overflows.
 */
lh_bool_t
lh_draw_png_try_bound(lh_u32_t width, lh_u32_t height, lh_usize_t *bound);

/**
 * @brief Encode an image as an 8-bit RGBA PNG.
 *
 * ::lh_draw_png_try_decode gives back the same pixels, those under a zero alpha
 * included. The scanlines are gathered in a buffer from the runtime allocator,
 * freed before the call returns.
 *
 * @param encoder  Caller-owned DEFLATE state (::lh_compress_deflate_encoder_init),
 *                 used as scratch.
 * @param image    Image to encode; not null, not empty.
 * @param out      The caller's buffer of @p capacity bytes.
 * @param capacity Its size; ::lh_draw_png_try_bound always suffices.
 * @param written  Receives the size of the PNG on success.
 * @return ::lh_bool_true on success; ::lh_bool_false for an empty image, one too
 *         large, a buffer too small or no memory, with @p written unchanged.
 */
lh_bool_t
lh_draw_png_try_encode(lh_compress_deflate_encoder_t *encoder, const lh_draw_image_t *image,
                       lh_byte_t *out, lh_usize_t capacity, lh_usize_t *written);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_PNG_H */
