/**
 * @file scale.c
 * @brief `2^shift` as ::lh_real_t, built by multiplying by two.
 */

#include <lh/core/xpt/scale.h>

#if LH_REAL_ENABLED

#    include <lh/core/bool.h>
#    include <lh/core/cast/static.h>
#    include <lh/core/math/ops.h>

lh_real_t
lh_xpt_scale_pow2(lh_sint_t shift)
{
    const lh_bool_t negative = lh_cast_static(lh_bool_t, lh_math_is_negative(shift));
    lh_real_t result = 1.0f;

    for (lh_uint_t rest = lh_cast_static(lh_uint_t, lh_math_abs(shift)); lh_math_gt(rest, 0U);
         rest = lh_math_sub_one(rest))
    {
        result = result * 2.0f;
    }
    return negative ? 1.0f / result : result;
}

#endif /* LH_REAL_ENABLED */
