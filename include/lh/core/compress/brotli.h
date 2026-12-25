/**
 * @file brotli.h
 * @brief RFC 7932 Brotli decoder in caller-owned buffers.
 *
 * Composes the Brotli bit/prefix reader (lh/core/compress/brotli/prefix.h) and
 * static dictionary (lh/core/compress/brotli/dict.h) to decode complete Brotli
 * streams into a caller-supplied output buffer. Supports uncompressed,
 * metadata, and compressed meta-blocks, block switching, context modeling,
 * distance ring buffer, and all 121 static dictionary transforms.
 */

#ifndef LH_COMPRESS_BROTLI_H
#define LH_COMPRESS_BROTLI_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/numeric/fixed/types.h>
#include <lh/core/size.h>
#include <lh/core/void.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Decode a complete RFC 7932 Brotli stream from @p input into @p output.
 *
 * @param input           Borrowed compressed Brotli stream bytes.
 * @param input_size      Readable byte count in @p input.
 * @param output          Caller-owned destination buffer (must not overlap @p input).
 * @param output_capacity Capacity of @p output in bytes.
 * @param decoded_size    Receives decoded byte count on success.
 * @return ::lh_bool_true when a complete valid Brotli stream was decoded into
 *         @p output; ::lh_bool_false on malformed input, truncation, or
 *         insufficient @p output_capacity.
 */
lh_bool_t
lh_compress_brotli_try_decode(const lh_byte_t *input, lh_usize_t input_size, lh_byte_t *output,
                              lh_usize_t output_capacity, lh_usize_t *decoded_size);

/** @brief Checked form of ::lh_compress_brotli_try_decode. */
lh_void
lh_compress_brotli_decode(const lh_byte_t *input, lh_usize_t input_size, lh_byte_t *output,
                          lh_usize_t output_capacity, lh_usize_t *decoded_size);

LH_COMPILER_EXTERN_C_END

#endif /* LH_COMPRESS_BROTLI_H */
