/**
 * @file ibm.c
 * @brief The IBM System/360 float of one XPORT v5 numeric cell.
 */

#include <lh/core/xpt/ibm.h>
#include <lh/core/assert.h>
#include <lh/core/bit/endian.h>
#include <lh/core/bit/ops.h>
#include <lh/core/char/map.h>
#include <lh/core/math/ops.h>
#include <lh/core/real.h>
#include <lh/core/util/char.h>
#include <lh/core/xpt/scale.h>

lh_bool_t
lh_xpt_ibm_is_missing(const lh_byte_ptr cell)
{
    lh_assert_runtime_ref(cell);
    return lh_cast_static(
        lh_bool_t,
        lh_math_eq(lh_char_ord_to(lh_sint_t, cell[0]), lh_char_ord(lh_char_map_period)));
}

lh_bool_t
lh_xpt_ibm_is_negative(const lh_byte_ptr cell)
{
    lh_assert_runtime_ref(cell);
    return lh_cast_static(lh_bool_t, !lh_math_is_zero(lh_bit_and(cell[0], 0x80U)));
}

lh_uint_t
lh_xpt_ibm_get_exponent(const lh_byte_ptr cell)
{
    lh_assert_runtime_ref(cell);
    return lh_cast_static(lh_uint_t, lh_bit_and(cell[0], 0x7FU));
}

lh_u32_t
lh_xpt_ibm_get_mantissa(const lh_byte_ptr cell)
{
    lh_assert_runtime_ref(cell);
    const lh_byte_ptr bytes = lh_ptr_add_by_offset(const lh_byte_t, cell, 1U);
    return lh_bit_shr(lh_bit_unpack_be32(bytes), 8U);
}

lh_sint_t
lh_xpt_ibm_get_shift(const lh_byte_ptr cell)
{
    const lh_sint_t exponent = lh_cast_static(lh_sint_t, lh_xpt_ibm_get_exponent(cell));
    return lh_math_mul(4, lh_math_sub(exponent, 70));
}

#if LH_REAL_ENABLED

lh_real_t
lh_xpt_ibm_get_value(const lh_byte_ptr cell)
{
    lh_assert_runtime_ref(cell);
    const lh_real_t mantissa = lh_cast_static(lh_real_t, lh_xpt_ibm_get_mantissa(cell));
    const lh_real_t scaled = mantissa * lh_xpt_scale_pow2(lh_xpt_ibm_get_shift(cell));
    return lh_xpt_ibm_is_negative(cell) ? -scaled : scaled;
}

#endif /* LH_REAL_ENABLED */
