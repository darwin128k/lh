/**
 * @file huffman.h
 * @brief Canonical MSB-first JPEG Huffman table with 8-bit fast lookup.
 */

#ifndef LH_DRAW_JPEG_HUFFMAN_H
#define LH_DRAW_JPEG_HUFFMAN_H

#include <lh/core/bool.h>
#include <lh/core/byte/ptr.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/draw/jpeg/huffman/fields.h>
#include <lh/core/size.h>

/**
 * @struct lh_draw_jpeg_huffman
 * @brief Decodes MSB-first canonical Huffman codes of length `1..16`.
 */
struct lh_draw_jpeg_huffman
{
    /** Members: ::lh_draw_jpeg_huffman_fields. */
    lh_draw_jpeg_huffman_fields(lh_byte_t, lh_u16_t, lh_s32_t, lh_bool_t);
};

/** @copybrief lh_draw_jpeg_huffman */
typedef struct lh_draw_jpeg_huffman lh_draw_jpeg_huffman_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief True when @p self holds a valid built Huffman table. */
lh_bool_t
lh_draw_jpeg_huffman_is_valid(const lh_draw_jpeg_huffman_t *self);

/**
 * @brief Build a canonical Huffman table from 16 code-length counts and @p symbols.
 * @return ::lh_bool_true on valid table, ::lh_bool_false if symbol count exceeds 256.
 */
lh_bool_t
lh_draw_jpeg_huffman_try_build(lh_draw_jpeg_huffman_t *self, const lh_byte_t counts[16],
                               const lh_byte_t *symbols, lh_usize_t sym_count);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_JPEG_HUFFMAN_H */
