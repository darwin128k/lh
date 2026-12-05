/**
 * @file ibm.h
 * @brief One numeric cell of a SAS XPORT v5 dataset: an IBM System/360 float.
 *
 * XPORT v5 does not store IEEE 754. A number is eight bytes: the first holds
 * the sign in its top bit and a base-16 exponent biased by 64 in the other
 * seven, the next three hold a 24-bit mantissa, and the remaining four are
 * zero. The value is `mantissa * 16^(exponent - 64) / 2^24`, which is
 * `mantissa * 2^(4 * (exponent - 70))` — ::lh_xpt_ibm_get_value computes it
 * through ::lh_math_pow2_real, so nothing here calls libm.
 *
 * A cell whose first byte is `.` holds no value at all: it is the missing
 * value SAS writes for a blank observation, and ::lh_xpt_ibm_is_missing is
 * that test. The cell is otherwise decoded as a number.
 *
 * The integer parts — ::lh_xpt_ibm_is_missing, ::lh_xpt_ibm_is_negative,
 * ::lh_xpt_ibm_get_exponent, ::lh_xpt_ibm_get_mantissa and
 * ::lh_xpt_ibm_get_shift — are there in every build, so a build without a
 * real type (::LH_REAL_NONE) still decodes a cell exactly by hand: multiply
 * the mantissa by two raised to the shift and apply the sign of the first
 * byte. Only ::lh_xpt_ibm_get_value, which hands the number over as
 * ::lh_real_t, is left out there.
 *
 * Every function reads the bytes in place. Nothing is owned and nothing is
 * copied: @p cell must stay readable while the result is used, and
 * ::lh_xpt_ibm_get_mantissa reads one byte past the three it keeps, so a cell
 * of fewer than ::LH_XPT_IBM_CELL_SIZE bytes must not be handed to it.
 */

#ifndef LH_XPT_IBM_H
#define LH_XPT_IBM_H

#include <lh/core/bool.h>
#include <lh/core/byte/ptr.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/real.h>

/**
 * @def LH_XPT_IBM_CELL_SIZE
 * @brief Bytes one XPORT v5 numeric cell takes: eight.
 *
 * The decoder reads the first five of them (sign and exponent, then the
 * three-byte mantissa through a four-byte load). A cell shorter than this is
 * not an XPORT v5 number; ::lh_xpt_try_get_number refuses it.
 */
#define LH_XPT_IBM_CELL_SIZE 8U

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief True when @p cell holds the missing value: its first byte is `.`.
 *
 * @param cell First byte of the numeric cell; not null.
 * @return ::lh_bool_true for a missing value, ::lh_bool_false for a number.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p cell is ::lh_null.
 */
lh_bool_t
lh_xpt_ibm_is_missing(const lh_byte_ptr cell);

/**
 * @brief True when the number in @p cell is negative: bit `0x80` of its first byte.
 *
 * @param cell First byte of the numeric cell; not null.
 * @return ::lh_bool_true for a negative number, ::lh_bool_false otherwise.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p cell is ::lh_null.
 */
lh_bool_t
lh_xpt_ibm_is_negative(const lh_byte_ptr cell);

/**
 * @brief The base-16 exponent of @p cell, still biased by 64.
 *
 * @param cell First byte of the numeric cell; not null.
 * @return The low seven bits of the first byte, `0..127`; a zero exponent
 *         field marks a true zero.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p cell is ::lh_null.
 */
lh_uint_t
lh_xpt_ibm_get_exponent(const lh_byte_ptr cell);

/**
 * @brief The 24-bit mantissa of @p cell as an integer, not yet scaled.
 *
 * @param cell First byte of the numeric cell; at least five bytes must be
 *             readable from it.
 * @return Bytes 1..3 read big-endian, `0..0xFFFFFF`.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p cell is ::lh_null.
 */
lh_u32_t
lh_xpt_ibm_get_mantissa(const lh_byte_ptr cell);

/**
 * @brief The power of two ::lh_xpt_ibm_get_mantissa has to be multiplied by.
 *
 * @param cell First byte of the numeric cell; not null.
 * @return `4 * (exponent - 70)`, which lies in `[-280, 228]`.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p cell is ::lh_null.
 */
lh_sint_t
lh_xpt_ibm_get_shift(const lh_byte_ptr cell);

#if LH_REAL_ENABLED

/**
 * @brief The number in @p cell as ::lh_real_t.
 *
 * `mantissa * 2^shift` with the sign of the first byte applied. A missing
 * value is decoded as the (meaningless) number its bytes spell out — ask
 * ::lh_xpt_ibm_is_missing first.
 *
 * @param cell First byte of the numeric cell; at least five bytes must be
 *             readable from it.
 * @return The value, exact for every mantissa and exponent an XPORT file
 *         holds that stays inside the normal range of ::lh_real_t.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p cell is ::lh_null.
 */
lh_real_t
lh_xpt_ibm_get_value(const lh_byte_ptr cell);

#endif /* LH_REAL_ENABLED */

LH_COMPILER_EXTERN_C_END

#endif /* LH_XPT_IBM_H */
