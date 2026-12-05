/**
 * @file scalar.c
 * @brief One coordinate of the drawing format: s16, little-endian.
 */

#include <lh/core/draw/scalar.h>

#include <lh/core/bit/endian.h>
#include <lh/core/util/interval.h>

#if !(LH_COMPILER_TYPE_IS_GCC_LIKE || (LH_COMPILER_TYPE == LH_COMPILER_TYPE_MSVC))
/** The sign bit of a 16-bit coordinate. */
#    define LH_DRAW_SCALAR_SIGN 0x8000
#endif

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
    const lh_u16_t raw = lh_bit_unpack_le16(in);
#if LH_COMPILER_TYPE_IS_GCC_LIKE || (LH_COMPILER_TYPE == LH_COMPILER_TYPE_MSVC)
    /* Two's-complement conversion is exact on GCC, Clang and MSVC and compiles
       to a single sign-extension instruction (ext.l on 68000). */
    return lh_cast_static(lh_math_scalar_t, lh_cast_static(lh_s16_t, raw));
#else
    /* Sign extension with no implementation-defined conversion: flip the sign bit, then
       take it back off: 0x0000..0x7FFF stay, 0x8000..0xFFFF become -32768..-1. */
    return lh_cast_static(lh_math_scalar_t,
                          lh_bit_xor(lh_cast_static(lh_math_scalar_t, raw), LH_DRAW_SCALAR_SIGN) -
                              LH_DRAW_SCALAR_SIGN);
#endif
}
