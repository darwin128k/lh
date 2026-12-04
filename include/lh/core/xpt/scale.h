/**
 * @file scale.h
 * @brief `2^shift` as ::lh_real_t: the scale an IBM System/360 mantissa needs.
 *
 * A SAS XPORT v5 number is a 24-bit integer mantissa times a power of sixteen,
 * and a power of sixteen is a power of two with an even exponent
 * (::lh_xpt_ibm_get_shift). This brick is that power of two, built by
 * multiplying by two in a loop: no libm, no `ldexp`, and no `double` literal
 * that would pull the software path into a single-precision image.
 *
 * With ::LH_REAL_DOUBLE every product is a power of two inside the normal
 * range, so nothing is rounded. With ::LH_REAL_FLOAT the scale stays exact only
 * while it lies inside `[-126, 127]`: a value that leaves the normal range of a
 * `float` has the low bits of its mantissa rounded away, and a shift beyond
 * that range gives a zero or an infinity instead of a number.
 *
 * By the rules of the library a power of two for ::lh_real_t belongs in
 * `lh/core/math`; this is the brick's own kernel until that one exists.
 *
 * It owns nothing and allocates nothing. It is the scale
 * ::lh_xpt_ibm_get_value multiplies its mantissa by, and the reason that
 * function needs no `ldexp`.
 */

#ifndef LH_XPT_SCALE_H
#define LH_XPT_SCALE_H

#include <lh/core/real.h>

#if LH_REAL_ENABLED

#    include <lh/core/compiler/extern/c.h>
#    include <lh/core/numeric/types.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Two raised to the power @p shift.
 *
 * Built by multiplying by two once per unit of @p shift, so every product is
 * itself a power of two and the work is linear in the exponent.
 *
 * @param shift Exponent to raise two to; its absolute value must not exceed
 *              `1000`, which is far above anything an XPORT exponent field can
 *              produce (::lh_xpt_ibm_get_shift stays within `[-280, 228]`).
 * @return `2^shift`: `1` for a zero shift, a power of two otherwise.
 *
 * @warning @p shift is taken as given: outside the range above the result is
 *          an infinity or a zero rather than an error, and
 *          `lh_math_abs(INT_MIN)` is undefined.
 */
lh_real_t
lh_xpt_scale_pow2(lh_sint_t shift);

LH_COMPILER_EXTERN_C_END

#endif /* LH_REAL_ENABLED */

#endif /* LH_XPT_SCALE_H */
