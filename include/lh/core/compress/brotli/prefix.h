/**
 * @file prefix.h
 * @brief LSB-first bit reader, canonical Huffman trees, and RFC 7932 prefix decoders for Brotli.
 */

#ifndef LH_COMPRESS_BROTLI_PREFIX_H
#define LH_COMPRESS_BROTLI_PREFIX_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/numeric/fixed/types.h>
#include <lh/core/size.h>
#include <lh/core/void.h>

/** @brief Maximum alphabet size across all Brotli Huffman trees (Insert-and-Copy = 704). */
#define LH_COMPRESS_BROTLI_MAX_ALPHABET 704U

/** @brief Maximum Huffman code bit length in Brotli (RFC 7932 Section 3.4). */
#define LH_COMPRESS_BROTLI_MAX_BITS 15U

/**
 * @struct lh_compress_brotli_bits
 * @brief Non-owning LSB-first bit stream reader over a byte buffer.
 */
struct lh_compress_brotli_bits
{
    const lh_byte_t *data;
    lh_usize_t size;
    lh_usize_t byte_pos;
    lh_u64_t bit_buf;
    lh_u32_t bit_count;
};

/** @copybrief lh_compress_brotli_bits */
typedef struct lh_compress_brotli_bits lh_compress_brotli_bits_t;

/** @brief Number of bits resolved in one table lookup for Huffman codes. */
#define LH_COMPRESS_BROTLI_LUT_BITS 6U

/** @brief Size of the root Huffman lookup table. */
#define LH_COMPRESS_BROTLI_LUT_SIZE (1U << LH_COMPRESS_BROTLI_LUT_BITS)

/**
 * @struct lh_compress_brotli_huff
 * @brief Canonical Huffman table for up to ::LH_COMPRESS_BROTLI_MAX_ALPHABET symbols.
 */
struct lh_compress_brotli_huff
{
    lh_u16_t lut[LH_COMPRESS_BROTLI_LUT_SIZE];
    lh_u16_t counts[LH_COMPRESS_BROTLI_MAX_BITS + 1U];
    lh_u16_t symbols[LH_COMPRESS_BROTLI_MAX_ALPHABET];
    lh_u16_t num_syms;
};

/** @copybrief lh_compress_brotli_huff */
typedef struct lh_compress_brotli_huff lh_compress_brotli_huff_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Initialize @p self over @p data of @p size bytes. */
lh_void
lh_compress_brotli_bits_init(lh_compress_brotli_bits_t *self, const lh_byte_t *data,
                             lh_usize_t size);

/** @brief Ensure at least @p nbits (up to 32) are buffered, returning false on EOF. */
lh_bool_t
lh_compress_brotli_bits_fill(lh_compress_brotli_bits_t *self, lh_u32_t nbits);

/** @brief Read @p nbits (0..24) LSB-first into @p out. */
lh_bool_t
lh_compress_brotli_bits_read(lh_compress_brotli_bits_t *self, lh_u32_t nbits, lh_u32_t *out);

/** @brief Advance past buffered zero padding to the next byte boundary. */
lh_bool_t
lh_compress_brotli_bits_align_zero(lh_compress_brotli_bits_t *self);

/** @brief Read one raw aligned byte; @p bits must already be byte-aligned. */
lh_bool_t
lh_compress_brotli_bits_read_aligned_bytes(lh_compress_brotli_bits_t *self, lh_byte_t *dst,
                                           lh_usize_t count);

/** @brief Build a canonical Huffman table from @p lengths (`0..15`) of @p num_syms entries. */
lh_bool_t
lh_compress_brotli_huff_build(lh_compress_brotli_huff_t *self, const lh_u8_t *lengths,
                              lh_u32_t num_syms);

/** @brief Decode one symbol from @p bits using @p self. */
lh_bool_t
lh_compress_brotli_huff_read_sym(const lh_compress_brotli_huff_t *self,
                                 lh_compress_brotli_bits_t *bits, lh_u16_t *out_sym);

/** @brief Read and build an RFC 7932 prefix code tree for @p alphabet_size symbols. */
lh_bool_t
lh_compress_brotli_huff_read_tree(lh_compress_brotli_huff_t *self, lh_compress_brotli_bits_t *bits,
                                  lh_u32_t alphabet_size);

/** @brief Decode a block-type count (`1..16777216+`) per RFC 7932 Section 6. */
lh_bool_t
lh_compress_brotli_read_block_len(const lh_compress_brotli_huff_t *huff,
                                  lh_compress_brotli_bits_t *bits, lh_u32_t *out_len);

/**
 * @brief Decode a 704-symbol Insert-and-Copy command (RFC 7932 Section 5).
 */
lh_bool_t
lh_compress_brotli_decode_iac(lh_u16_t code, lh_compress_brotli_bits_t *bits,
                              lh_u32_t *out_insert_len, lh_u32_t *out_copy_len,
                              lh_bool_t *out_dist_zero);

/** @brief Read an RFC 7932 variable-length integer (`1..256`). */
lh_bool_t
lh_compress_brotli_read_varlen(lh_compress_brotli_bits_t *bits, lh_u32_t *out_val);

/** @brief Decode an RFC 7932 context map of @p map_size entries for @p num_trees trees. */
lh_bool_t
lh_compress_brotli_read_context_map(lh_compress_brotli_bits_t *bits, lh_u32_t map_size,
                                    lh_u32_t num_trees, lh_u8_t *out_map);

/**
 * @brief Advance one symbol in a block-type stream, switching block type and
 *        reading the next block length when @p rem_len reaches zero.
 */
lh_bool_t
lh_compress_brotli_step_block_type(lh_compress_brotli_bits_t *bits,
                                   const lh_compress_brotli_huff_t *btype_tree,
                                   const lh_compress_brotli_huff_t *blen_tree, lh_u32_t nbltypes,
                                   lh_u32_t *cur_type, lh_u32_t *prev_type, lh_u32_t *rem_len);

LH_COMPILER_EXTERN_C_END

#endif /* LH_COMPRESS_BROTLI_PREFIX_H */
