/**
 * @file soft.h
 * @brief Single-precision square root in integers: ::lh_math_float_sqrt_soft.
 *
 * The root for a CPU without an instruction for it. ::lh_math_float_sqrt takes
 * this one there by itself (lh/core/compiler/arch/sqrt.h); call that one. It uses
 * no float arithmetic at all, so a build without an FPU does not pull the
 * compiler's software float in for it.
 */

#ifndef LH_MATH_FLOAT_SQRT_SOFT_H
#define LH_MATH_FLOAT_SQRT_SOFT_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/numeric/float.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Square root of @p x, one bit of it per step.
 *
 * @param x Value; a zero keeps its sign, a negative value gives NaN, infinity and
 *          NaN give themselves.
 * @return `sqrt(x)`, correctly rounded to the nearest: the same bits the
 *         instruction of a CPU gives.
 */
lh_float_t
lh_math_float_sqrt_soft(lh_float_t x);

LH_COMPILER_EXTERN_C_END

#endif /* LH_MATH_FLOAT_SQRT_SOFT_H */
