/**
 * @file sqrt.c
 * @brief Implementation of `lh/core/math/float/sqrt.h`.
 *
 * Built with `-fno-math-errno` on GCC / Clang (CMakeLists.txt): without it the
 * builtin keeps a call to libm's `sqrtf` beside the CPU instruction. A CPU with
 * no such instruction would be left with that call alone, so it takes the root
 * in integers instead.
 */

#include <lh/core/compiler/arch/sqrt.h>
#include <lh/core/compiler/type.h>
#include <lh/core/math/float/sqrt.h>
#include <lh/core/math/float/sqrt/soft.h>

#if LH_COMPILER_TYPE == LH_COMPILER_TYPE_MSVC
#    include <math.h>
#endif

lh_float_t
lh_math_float_sqrt(lh_float_t x)
{
#if LH_COMPILER_TYPE == LH_COMPILER_TYPE_MSVC
    return sqrtf(x);
#elif LH_COMPILER_TYPE_IS_GCC_LIKE && LH_COMPILER_ARCH_HAS_FLOAT_SQRT
    return __builtin_sqrtf(x);
#else
    return lh_math_float_sqrt_soft(x);
#endif
}
