/**
 * @file scalar.c
 * @brief One coordinate of the drawing format: s16, little-endian.
 */

#include <lh/core/draw/scalar.h>

#include <lh/core/bit/endian.h>
#include <lh/core/util/interval.h>

/** The sign bit of a 16-bit coordinate. */
#define LH_DRAW_SCALAR_SIGN 0x8000

lh_bool_t
lh_draw_scalar_is_packable(lh_math_scalar_t value)
{
    return lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, value);
}

lh_void
lh_draw_scalar_pack(lh_math_scalar_t value, lh_byte_ptr out)
{
    lh_bit_pack_le16(lh_cast_static(lh_u16_t, value), out);
}

lh_math_scalar_t
lh_draw_scalar_unpack(const lh_byte_ptr in)
{
    /* Sign extension with no implementation-defined conversion: flip the sign bit, then
       take it back off: 0x0000..0x7FFF stay, 0x8000..0xFFFF become -32768..-1. */
    const lh_math_scalar_t raw = lh_cast_static(lh_math_scalar_t, lh_bit_unpack_le16(in));
    return lh_bit_xor(raw, LH_DRAW_SCALAR_SIGN) - LH_DRAW_SCALAR_SIGN;
}
