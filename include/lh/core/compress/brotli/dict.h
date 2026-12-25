/**
 * @file dict.h
 * @brief RFC 7932 Brotli static dictionary, 121 word transforms, and context lookup.
 */

#ifndef LH_COMPRESS_BROTLI_DICT_H
#define LH_COMPRESS_BROTLI_DICT_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/numeric/fixed/types.h>
#include <lh/core/size.h>

/** @brief Byte length of the RFC 7932 static dictionary. */
#define LH_COMPRESS_BROTLI_DICT_DATA_SIZE 122784U

/** @brief Maximum word length in the RFC 7932 static dictionary. */
#define LH_COMPRESS_BROTLI_DICT_MAX_WORD_LEN 24U

/** @brief Number of RFC 7932 dictionary transforms. */
#define LH_COMPRESS_BROTLI_DICT_NUM_TRANSFORMS 121U

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Return pointer to the 122784-byte RFC 7932 static dictionary. */
const lh_byte_t *
lh_compress_brotli_dict_get_data(void);

/** @brief Return dictionary byte offset for words of @p len (`0..24`). */
lh_u32_t
lh_compress_brotli_dict_get_offset(lh_usize_t len);

/** @brief Return bit width of dictionary word index for @p len (`0..24`). */
lh_u8_t
lh_compress_brotli_dict_get_size_bits(lh_usize_t len);

/**
 * @brief Transform one dictionary word according to RFC 7932 Appendix B.
 *
 * @param word_len     Base dictionary word length (`4..24`).
 * @param word_idx     Index of the word within @p word_len.
 * @param transform_id Transform index (`0..120`).
 * @param out          Destination buffer (must hold up to 38 bytes).
 * @param out_cap      Capacity of @p out in bytes.
 * @param out_len      Receives transformed byte count on success.
 * @return ::lh_bool_true on success; ::lh_bool_false if arguments are invalid
 *         or @p out_cap is too small.
 */
lh_bool_t
lh_compress_brotli_dict_apply_transform(lh_usize_t word_len, lh_usize_t word_idx,
                                        lh_usize_t transform_id, lh_byte_t *out, lh_usize_t out_cap,
                                        lh_usize_t *out_len);

/**
 * @brief Compute 6-bit literal context (`0..63`) for @p mode (`0..3`) and
 *        the two preceding output bytes @p prev1 (most recent) and @p prev2.
 */
lh_u8_t
lh_compress_brotli_context_lookup(lh_u8_t mode, lh_byte_t prev1, lh_byte_t prev2);

LH_COMPILER_EXTERN_C_END

#endif /* LH_COMPRESS_BROTLI_DICT_H */
