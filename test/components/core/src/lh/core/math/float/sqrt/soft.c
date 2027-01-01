/**
 * @file soft.c
 * @brief Tests for `lh/core/math/float/sqrt/soft.h`: bit for bit against the host's root.
 */

#include <math.h>

#include <lh/core/math/float/bits.h>
#include <lh/core/math/float/sqrt/soft.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_u32_t
soft_bits(lh_u32_t bits)
{
    return lh_math_float_to_bits(lh_math_float_sqrt_soft(lh_math_float_from_bits(bits)));
}

lh_u32_t
host_bits(lh_u32_t bits)
{
    return lh_math_float_to_bits(sqrt(lh_math_float_from_bits(bits)));
}

/* From one number to the next: a prime, so that every exponent and all the low
   bits of the fraction come up. */
#define SWEEP_STEP 4099U

lh_void
math_float_sqrt_soft_every_kind_of_number_has_the_bits_of_the_host(lh_test_t *test)
{
    for (lh_u32_t bits = 0; bits < LH_MATH_FLOAT_INFINITY_BITS; bits += SWEEP_STEP)
    {
        lh_test_at(test, bits);
        lh_test_require_eq(test, soft_bits(bits), host_bits(bits));
    }
}

lh_void
math_float_sqrt_soft_the_edges_of_every_exponent(lh_test_t *test)
{
    for (lh_u32_t exponent = 0; exponent < LH_MATH_FLOAT_EXPONENT_MAX; exponent++)
    {
        const lh_u32_t first = exponent << LH_MATH_FLOAT_MANTISSA_BITS;
        const lh_u32_t last = first + (1U << LH_MATH_FLOAT_MANTISSA_BITS) - 1U;

        const lh_u32_t bitss[] = {first, first + 1U, last - 1U, last};

        for (lh_usize_t i_bits = 0; i_bits < sizeof(bitss) / sizeof(bitss[0]); ++i_bits)
        {
            const lh_u32_t bits = bitss[i_bits];

            lh_test_at(test, bits);
            lh_test_require_eq(test, soft_bits(bits), host_bits(bits));
        }
    }
}

lh_void
math_float_sqrt_soft_zero_keeps_its_sign(lh_test_t *test)
{
    lh_test_check_eq(test, soft_bits(0U), 0U);
    lh_test_check_eq(test, soft_bits(1U << LH_MATH_FLOAT_SIGN_SHIFT),
                     1U << LH_MATH_FLOAT_SIGN_SHIFT);
}

lh_void
math_float_sqrt_soft_negative_is_nan(lh_test_t *test)
{
    lh_test_check(test, isnan(lh_math_float_sqrt_soft(-1.0f)));
    lh_test_check(test, isnan(lh_math_float_sqrt_soft(-1e-40f)));
    lh_test_check(test, isnan(lh_math_float_sqrt_soft(-INFINITY)));
}

lh_void
math_float_sqrt_soft_infinity_and_nan_give_themselves(lh_test_t *test)
{
    lh_test_check_eq(test, soft_bits(LH_MATH_FLOAT_INFINITY_BITS), LH_MATH_FLOAT_INFINITY_BITS);
    lh_test_check_eq(test, soft_bits(LH_MATH_FLOAT_NAN_BITS), LH_MATH_FLOAT_NAN_BITS);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(math_float_sqrt_soft, every_kind_of_number_has_the_bits_of_the_host),
    lh_test_entry_of(math_float_sqrt_soft, the_edges_of_every_exponent),
    lh_test_entry_of(math_float_sqrt_soft, zero_keeps_its_sign),
    lh_test_entry_of(math_float_sqrt_soft, negative_is_nan),
    lh_test_entry_of(math_float_sqrt_soft, infinity_and_nan_give_themselves),
};

const lh_test_list_t lh_core_math_float_sqrt_soft_tests = lh_test_list_initializer(entries);
