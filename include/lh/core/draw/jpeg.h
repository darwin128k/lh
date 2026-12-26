/**
 * @file jpeg.h
 * @brief Non-owning baseline JPEG (`SOF0`) probe and RGBA8888 decoder.
 *
 * Composes ::lh_draw_jpeg_bits_t, ::lh_draw_jpeg_huffman_t, ::lh_math_idct8x8,
 * and ::lh_draw_color_from_ycbcr. Supports 8-bit grayscale and YCbCr (4:4:4,
 * 4:2:2, 4:4:0, 4:2:0) baseline sequential JPEGs with optional `DRI`/`RST`.
 */

#ifndef LH_DRAW_JPEG_H
#define LH_DRAW_JPEG_H

#include <lh/core/draw/jpeg/bits.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Decode one 8x8 entropy-coded JPEG block, dequantize it, and run ::lh_math_idct8x8.
 */
lh_bool_t
lh_draw_jpeg_decode_block(lh_draw_jpeg_bits_t *bits, const lh_draw_jpeg_huffman_t *dc_tbl,
                          const lh_draw_jpeg_huffman_t *ac_tbl, const lh_u16_t quant[64],
                          lh_s32_t *dc_pred, lh_byte_t *out, lh_usize_t out_stride);

/**
 * @brief Read and validate a baseline JPEG (`SOF0`) header without decoding pixels.
 * @return ::lh_bool_true on valid `SOI`..`SOF0`, ::lh_bool_false otherwise.
 */
lh_bool_t
lh_draw_jpeg_try_probe(const lh_byte_t *data, lh_usize_t size, lh_u32_t *out_width,
                       lh_u32_t *out_height);

/**
 * @brief Decode a baseline JPEG (`SOF0`) stream into straight-alpha RGBA8888.
 *
 * @p out_rgba must hold at least `width * height * 4` bytes.
 */
lh_bool_t
lh_draw_jpeg_try_decode(const lh_byte_t *data, lh_usize_t size, lh_byte_t *out_rgba,
                        lh_usize_t out_capacity, lh_u32_t *out_width, lh_u32_t *out_height);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_JPEG_H */
