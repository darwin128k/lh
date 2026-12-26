/**
 * @file idct8x8.h
 * @brief Integer 8x8 2D Inverse Discrete Cosine Transform (IDCT) brick.
 *
 * Pure integer fixed-point implementation (no floating point) with level shift
 * (+128) and clamping to `[0, 255]`, suitable for JPEG and block-based video.
 */

#ifndef LH_MATH_IDCT8X8_H
#define LH_MATH_IDCT8X8_H

#include <lh/core/byte/ptr.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/size.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Clamp a signed 32-bit integer to an 8-bit unsigned sample `[0, 255]`.
 */
lh_byte_t
lh_math_idct8x8_clamp_u8(lh_s32_t value);

/**
 * @brief Compute 8x8 2D IDCT over dequantized @p coef and store 8-bit pixels.
 *
 * @param coef       64 row-major dequantized DCT coefficients.
 * @param out        Destination top-left byte; writes 8 rows of 8 bytes.
 * @param out_stride Byte stride between consecutive rows of @p out.
 */
lh_void
lh_math_idct8x8(const lh_s32_t coef[64], lh_byte_t *out, lh_usize_t out_stride);

LH_COMPILER_EXTERN_C_END

#endif /* LH_MATH_IDCT8X8_H */
