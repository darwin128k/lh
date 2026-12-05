/**
 * @file lanes.h
 * @brief The four 16-bit lanes of a 64-bit word: one byte value in each.
 *
 * Four bytes in a 32-bit value and four 16-bit lanes in a 64-bit word are the
 * same four numbers packed two ways. ::lh_bit_lanes_widen_u32 goes from the
 * first to the second, ::lh_bit_lanes_narrow_u32 comes back, and
 * ::lh_bit_lanes_div_255_round divides all four lanes by 255 at once, rounded
 * to nearest — the last step of an 8-bit blend (lh/core/draw/color.h), which
 * would otherwise take four divisions by 255.
 *
 * Lanes follow the bytes of the value: lane 0 holds bits 0..7, lane 3 bits
 * 24..31. A caller that only adds, multiplies and divides lanes never needs to
 * know which lane is which, since every lane is treated alike. A caller that
 * loads its bytes from memory (a pixel's R, G, B, A at four addresses) gets
 * them in memory order on a little-endian CPU and reversed on a big-endian one,
 * and picks the lane it means by the byte that lane came from.
 *
 * Every function is ::LH_ATTRIBUTE_FORCE_INLINE: each is three or four machine
 * instructions, and a call across translation units would cost more than the
 * work. Not the queue entity of `lh/core/lanes.h`.
 */

#ifndef LH_BIT_LANES_H
#define LH_BIT_LANES_H

#include <lh/core/attribute/force_inline.h>
#include <lh/core/bit/ops.h>
#include <lh/core/cast/static.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/numeric/fixed/types.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The four bytes of @p bytes, each in a 16-bit lane of a 64-bit word.
 *
 * Lane 0 is the lowest byte (bits 0..7), lane 1 bits 8..15, lane 2 bits 16..23,
 * lane 3 bits 24..31; the high half of every lane is zero, so the lanes can be
 * multiplied by a byte value and added to each other without spilling into the
 * next lane as long as no lane's result reaches 65536.
 *
 * @param bytes Value to spread.
 * @return `0x00AA00BB00CC00DD` for `0xAABBCCDD`: byte 0 (`DD`) in lane 0.
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_u64_t
lh_bit_lanes_widen_u32(lh_u32_t bytes)
{
    lh_u64_t lanes = lh_cast_static(lh_u64_t, bytes);
    lanes = lh_bit_and(lh_bit_or(lanes, lh_bit_shl(lanes, 16)), 0x0000FFFF0000FFFFULL);
    return lh_bit_and(lh_bit_or(lanes, lh_bit_shl(lanes, 8)), 0x00FF00FF00FF00FFULL);
}

/**
 * @brief The low byte of each of the four 16-bit lanes of @p lanes, packed back
 *        into one 32-bit value. Inverse of ::lh_bit_lanes_widen_u32.
 *
 * @param lanes Four lanes, each at most `0xFF` — the high half of a lane is not
 *              ignored, it would land in the next byte of the result.
 * @return Lane 0 in bits 0..7, lane 1 in bits 8..15, lane 2 in bits 16..23,
 *         lane 3 in bits 24..31.
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_u32_t
lh_bit_lanes_narrow_u32(lh_u64_t lanes)
{
    lh_u64_t pairs = lh_bit_and(lh_bit_or(lanes, lh_bit_shr(lanes, 8)), 0x0000FFFF0000FFFFULL);
    return lh_cast_static(lh_u32_t,
                          lh_bit_and(lh_bit_or(pairs, lh_bit_shr(pairs, 16)), 0xFFFFFFFFULL));
}

/**
 * @brief Every 16-bit lane of @p lanes divided by 255, rounded to nearest (half
 *        up) — what ::lh_math_div_round gives for one lane, four lanes at once.
 *
 * Four divisions by 255 in four shifts and adds: for a value below 65536,
 * `(x + 127) / 255` is `(t + (t >> 8)) >> 8` with `t = x + 128`, and the mask
 * keeps the bits a lane borrows from its neighbour out of the result. A vector
 * register has no neighbour to borrow from and does the same division with one
 * multiply-high: `(t * 257) >> 16` is `(t + (t >> 8)) >> 8` for every `t` below
 * 65536 (lh/core/draw/span.h).
 *
 * @param lanes Four lanes, each at most 65152: a larger one would carry into
 *              the next lane, since `x + 128` and then `t + (t >> 8)` must both
 *              stay inside 16 bits. A blend of 8-bit channels reaches 65025.
 * @return The lanes divided, each at most 255.
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_u64_t
lh_bit_lanes_div_255_round(lh_u64_t lanes)
{
    const lh_u64_t t = lanes + 0x0080008000800080ULL;
    const lh_u64_t rounded = t + lh_bit_and(lh_bit_shr(t, 8), 0x00FF00FF00FF00FFULL);
    return lh_bit_and(lh_bit_shr(rounded, 8), 0x00FF00FF00FF00FFULL);
}

/**
 * @brief Divide a pre-rounded 16-bit lane (`x + 128`, at most `65153`) by 255.
 *
 * Scalar single-lane counterpart to ::lh_bit_lanes_div_255_round for targets
 * without wide 64-bit arithmetic (where a 16-bit `(t + (t >> 8)) >> 8` stays
 * in word registers with no 64-bit helper calls).
 *
 * @param rounded Sum of the unscaled 8-bit weighted product and `0x80` (`<= 65153`).
 * @return Rounded 8-bit result in `[0, 255]`.
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_u8_t
lh_bit_lanes_div_255_rounded_u16(lh_u16_t rounded)
{
    const lh_u16_t sum = lh_cast_static(lh_u16_t, rounded + lh_bit_shr(rounded, 8));
    return lh_cast_static(lh_u8_t, lh_bit_shr(sum, 8));
}

LH_COMPILER_EXTERN_C_END

#endif /* LH_BIT_LANES_H */
