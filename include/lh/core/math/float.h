/**
 * @file float.h
 * @brief Freestanding single-precision scalar math over ::lh_float_t.
 *
 * Aggregates the binary32 helpers (`bits`, `finite`, `round`, `sqrt`, `ln2`,
 * `exp`, `expm1`, `log`, `pow`, `sin_cos`, `tan`, `tanh`) without requiring
 * `libm`. Include individual `<lh/core/math/float/*.h>` headers when only one
 * primitive is needed.
 */

#ifndef LH_MATH_FLOAT_H
#define LH_MATH_FLOAT_H

#include <lh/core/math/float/bits.h>
#include <lh/core/math/float/exp.h>
#include <lh/core/math/float/expm1.h>
#include <lh/core/math/float/finite.h>
#include <lh/core/math/float/ln2.h>
#include <lh/core/math/float/log.h>
#include <lh/core/math/float/pow.h>
#include <lh/core/math/float/round.h>
#include <lh/core/math/float/sin_cos.h>
#include <lh/core/math/float/sqrt.h>
#include <lh/core/math/float/tan.h>
#include <lh/core/math/float/tanh.h>

#endif /* LH_MATH_FLOAT_H */
