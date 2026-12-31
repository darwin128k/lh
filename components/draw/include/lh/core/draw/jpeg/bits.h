/**
 * @file bits.h
 * @brief MSB-first JPEG bit reader with `0xFF 0x00` byte-stuffing handling.
 */

#ifndef LH_DRAW_JPEG_BITS_H
#define LH_DRAW_JPEG_BITS_H

#include <lh/core/draw/jpeg/bits/fields.h>
#include <lh/core/draw/jpeg/huffman.h>

/**
 * @struct lh_draw_jpeg_bits
 * @brief MSB-first entropy-coded JPEG bitstream reader.
 */
struct lh_draw_jpeg_bits
{
    /** Members: ::lh_draw_jpeg_bits_fields. */
    lh_draw_jpeg_bits_fields(lh_byte_t, lh_usize_t, lh_u32_t, lh_u8_t, lh_bool_t);
};

/** @copybrief lh_draw_jpeg_bits */
typedef struct lh_draw_jpeg_bits lh_draw_jpeg_bits_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Initialize @p self over borrowed entropy-coded bytes [@p data, @p data + @p size). */
lh_void
lh_draw_jpeg_bits_init(lh_draw_jpeg_bits_t *self, const lh_byte_t *data, lh_usize_t size);

/** @brief Refill the bit buffer to at least 16 bits when available. */
lh_void
lh_draw_jpeg_bits_fill(lh_draw_jpeg_bits_t *self);

/** @brief Read @p nbits (`0..16`) MSB-first into @p out; false on truncated stream. */
lh_bool_t
lh_draw_jpeg_bits_try_read(lh_draw_jpeg_bits_t *self, lh_u8_t nbits, lh_u16_t *out);

/** @brief Read @p nbits (`0..16`) and sign-extend per JPEG magnitude coding. */
lh_bool_t
lh_draw_jpeg_bits_try_read_signed(lh_draw_jpeg_bits_t *self, lh_u8_t nbits, lh_s32_t *out);

/** @brief Decode one symbol using canonical Huffman table @p table. */
lh_bool_t
lh_draw_jpeg_bits_try_decode_huffman(lh_draw_jpeg_bits_t *self,
                                     const lh_draw_jpeg_huffman_t *table, lh_byte_t *out_sym);

/** @brief Consume a JPEG restart marker (`RST0..RST7`) and reset the bit buffer. */
lh_bool_t
lh_draw_jpeg_bits_try_restart(lh_draw_jpeg_bits_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_JPEG_BITS_H */
