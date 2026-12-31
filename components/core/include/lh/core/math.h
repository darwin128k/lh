/**
 * @file math.h
 * @brief Math umbrella: operator macros, integer floor helpers, 2D geometry,
 *        binary32 scalar math, and 3D vector / quaternion / matrix types.
 *
 * - **Arithmetic / comparison / bitwise macros** (`<lh/core/math/ops.h>`):
 *   expression-level helpers (`lh_math_min`, `lh_math_max`, `lh_math_clamp`,
 *   `lh_math_div_round`, `lh_math_div_ceil`, …); include `<lh/core/math/ops.h>`
 *   directly when only those macros are needed.
 * - **Integer floor division / modulo** (`<lh/core/math/floor.h>`):
 *   ::lh_math_floor_div, ::lh_math_floor_div_s32, ::lh_math_floor_mod.
 * - **Integer 2D geometry** (`point`, `size`, `rect`): screen / window
 *   value types on ::lh_math_scalar_t (`int`).
 * - **Float geometry / 3D / scalar math** (`fpoint`, `fsize`, `frect`,
 *   `vec` / `quat` / `mat4`, `<lh/core/math/float.h>`): continuous math on
 *   ::lh_math_fscalar_t (`float`), always in the library without `libm`.
 *
 * Requires nothing from `lh/os`. Safe in STM/embedded.
 *
 * The type-specific headers (`<lh/core/math/scalar.h>`, `<lh/core/math/point.h>`,
 * …) declare one thing each — include this file when you need several.
 */

#ifndef LH_MATH_H
#define LH_MATH_H

#include <lh/core/math/float.h>
#include <lh/core/math/floor.h>
#include <lh/core/math/frect.h>
#include <lh/core/math/mat4.h>
#include <lh/core/math/pi.h>
#include <lh/core/math/pow2.h>

#endif /* LH_MATH_H */
