/**
 * @file adler.h
 * @brief Adler-32, the checksum that ends a zlib stream (RFC 1950).
 *
 * Two 16-bit sums modulo ::LH_HASH_ADLER32_MODULUS packed into one value: the
 * sum of the bytes in the low half, the sum of those sums in the high one. A
 * value may be carried between calls, so independent input fragments are
 * processed without keeping a separate object. No input is owned.
 *
 * PNG stores its pixels as a zlib stream (lh/core/draw/png.h), which is where
 * LH needs it; gzip ends with a CRC-32 instead (lh/core/hash/crc.h).
 */

#ifndef LH_HASH_ADLER_H
#define LH_HASH_ADLER_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/ptr.h>
#include <lh/core/size.h>

/** @brief The largest prime below 65536; both sums are kept modulo it. */
#define LH_HASH_ADLER32_MODULUS 65521U

/** @brief The checksum of no bytes, and the value the first update starts from. */
#define LH_HASH_ADLER32_INITIAL 1U

/**
 * @brief Bytes that can be summed before the high sum could overflow 32 bits.
 *
 * The largest `n` for which `255 n (n + 1) / 2 + (n + 1) (65521 - 1)` fits.
 */
#define LH_HASH_ADLER32_BLOCK_MAX 5552U

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Update an Adler-32 over an additional byte sequence.
 * @param adler Value from a preceding call, or ::LH_HASH_ADLER32_INITIAL for the
 *              first one.
 * @param data Borrowed input; null is permitted only when @p size is zero.
 * @param size Number of input bytes.
 * @return The checksum of all processed bytes.
 */
lh_u32_t
lh_hash_adler32_update(lh_u32_t adler, const lh_ptr data, lh_usize_t size);

/**
 * @brief Calculate the Adler-32 of a complete byte sequence.
 * @param data Borrowed input; null is permitted only when @p size is zero.
 * @param size Number of input bytes.
 * @return The checksum, ::LH_HASH_ADLER32_INITIAL for an empty sequence.
 */
lh_u32_t
lh_hash_adler32(const lh_ptr data, lh_usize_t size);

LH_COMPILER_EXTERN_C_END

#endif /* LH_HASH_ADLER_H */
