/**
 * @file soft.c
 * @brief Implementation of `lh/core/math/float/sqrt/soft.h`.
 */

#include <lh/core/bit/scan.h>
#include <lh/core/cast/static.h>
#include <lh/core/math/float/bits.h>
#include <lh/core/math/float/sqrt/soft.h>
#include <lh/core/util/return.h>

/* The leading 1 of a normal number, which the format does not store. */
#define LH_MATH_FLOAT_SQRT_SOFT_ONE (1U << LH_MATH_FLOAT_MANTISSA_BITS)

/* The root is worked out to one bit more than it is stored with: the last one
   says which way to round. */
#define LH_MATH_FLOAT_SQRT_SOFT_TOP (LH_MATH_FLOAT_SQRT_SOFT_ONE << 1)

lh_float_t
lh_math_float_sqrt_soft(lh_float_t x)
{
    const lh_u32_t bits = lh_math_float_to_bits(x);
    const lh_u32_t magnitude = bits & ~(1U << LH_MATH_FLOAT_SIGN_SHIFT);
    lh_u32_t exponent = magnitude >> LH_MATH_FLOAT_MANTISSA_BITS;
    lh_u32_t rest = magnitude & (LH_MATH_FLOAT_SQRT_SOFT_ONE - 1U);
    lh_u32_t root = 0;
    lh_u32_t twice = 0;
    lh_u32_t bit;

    lh_return_if(magnitude == 0U || magnitude > LH_MATH_FLOAT_INFINITY_BITS, x);
    lh_return_if(bits != magnitude, lh_math_float_from_bits(LH_MATH_FLOAT_NAN_BITS));
    lh_return_if(magnitude == LH_MATH_FLOAT_INFINITY_BITS, x);

    /* Twice the bias keeps the exponent of a subnormal above zero. */
    exponent += 2U * LH_MATH_FLOAT_EXPONENT_BIAS;
    if (magnitude < LH_MATH_FLOAT_SQRT_SOFT_ONE)
    {
        const lh_u32_t shift =
            LH_MATH_FLOAT_MANTISSA_BITS - lh_cast_static(lh_u32_t, lh_bit_scan_reverse_u32(rest));

        rest <<= shift;
        exponent -= shift - 1U;
    }
    else
    {
        rest |= LH_MATH_FLOAT_SQRT_SOFT_ONE;
    }

    /* The exponent halves only when the power of two is even; an odd one lends a
       factor of two to the number. The bias is odd, so an even stored exponent
       is an odd power. */
    if ((exponent & 1U) == 0U)
    {
        rest <<= 1;
    }
    rest <<= 1;

    /* `rest` is what is left of the number, `twice` two times the root so far: a
       bit belongs to the root when (root + bit)^2 still fits. */
    for (bit = LH_MATH_FLOAT_SQRT_SOFT_TOP; bit != 0U; bit >>= 1)
    {
        const lh_u32_t step = twice + bit;

        if (step <= rest)
        {
            twice = step + bit;
            rest -= step;
            root += bit;
        }
        rest <<= 1;
    }

    /* A root is never halfway between two numbers: its square would need more bits
       than the format has. So the last bit alone rounds. */
    root = (root + 1U) >> 1;

    /* The leading 1 of the root adds itself to the exponent; a carry out of the
       rounding would too. */
    exponent = (exponent + LH_MATH_FLOAT_EXPONENT_BIAS) / 2U - LH_MATH_FLOAT_EXPONENT_BIAS;
    return lh_math_float_from_bits(((exponent - 1U) << LH_MATH_FLOAT_MANTISSA_BITS) + root);
}
