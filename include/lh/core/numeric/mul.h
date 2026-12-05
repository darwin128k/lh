/**
 * @file mul.h
 * @brief Full products: every bit of the product of two numbers, in a type
 *        twice their width.
 *
 * 64 by 64 bits: C has no 128-bit integer, and floating point conversion
 * (lh/real) lives on this one operation. GCC and Clang on 64-bit targets do
 * it in one instruction through `unsigned __int128`; everywhere else it is
 * four 32-bit products.
 *
 * 16 by 16 bits: a CPU with a 16-bit multiply and no 32-bit one (the 68000)
 * does it in one instruction, where `a * b` on 32-bit values is a library
 * call. Saying that both factors are 16-bit is what lets the compiler pick
 * the instruction; elsewhere it is the ordinary multiply.
 */

#ifndef LH_NUMERIC_MUL_H
#define LH_NUMERIC_MUL_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/numeric/fixed/types.h>
#include <lh/core/size.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief @p a times @p b, all 32 bits of it.
 *
 * @param a First factor.
 * @param b Second factor.
 * @return The product; it cannot overflow.
 */
lh_u32_t
lh_numeric_mul_u16_full(lh_u16_t a, lh_u16_t b);

/**
 * @brief @p a times @p b, all 32 bits of it, signed.
 *
 * @param a First factor.
 * @param b Second factor.
 * @return The product; it cannot overflow.
 */
lh_s32_t
lh_numeric_mul_s16_full(lh_s16_t a, lh_s16_t b);

/**
 * @brief @p a times @p b as ::lh_usize_t.
 *
 * Uses the 16-bit full multiply when both factors fit in 16 bits on a target
 * without a 32-bit multiply instruction (the 68000); elsewhere it is the
 * ordinary multiply.
 *
 * @param a First factor.
 * @param b Second factor.
 * @return The product (same wrap-around semantics as `a * b`).
 */
lh_usize_t
lh_numeric_mul_usize(lh_usize_t a, lh_usize_t b);

/**
 * @brief ::lh_numeric_mul_u64_full from four 32-bit products, on any target.
 *
 * @param a    First factor.
 * @param b    Second factor.
 * @param high Receives the upper 64 bits.
 * @return The lower 64 bits.
 */
lh_u64_t
lh_numeric_mul_u64_full_halves(lh_u64_t a, lh_u64_t b, lh_u64_t *high);

/**
 * @brief @p a times @p b, all 128 bits of it: one instruction where the
 *        compiler has a 128-bit type, ::lh_numeric_mul_u64_full_halves
 *        elsewhere.
 *
 * @param a    First factor.
 * @param b    Second factor.
 * @param high Receives the upper 64 bits.
 * @return The lower 64 bits.
 */
lh_u64_t
lh_numeric_mul_u64_full(lh_u64_t a, lh_u64_t b, lh_u64_t *high);

LH_COMPILER_EXTERN_C_END

#endif /* LH_NUMERIC_MUL_H */
