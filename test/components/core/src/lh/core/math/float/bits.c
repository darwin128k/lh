#include <lh/core/math/float/bits.h>
#include <lh/core/math/float/finite.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

lh_void
math_float_bits_the_bits_of_a_number_are_its_own(lh_test_t *test)
{
    lh_test_check_eq(test, lh_math_float_to_bits(1.0f), 0x3F800000U);
    lh_test_check_eq(test, lh_math_float_to_bits(-2.0f), 0xC0000000U);
    lh_test_check_eq(test, lh_math_float_to_bits(0.0f), 0x00000000U);
}

lh_void
math_float_bits_a_number_comes_back_from_its_bits(lh_test_t *test)
{
    lh_test_check_float_eq(test, lh_math_float_from_bits(0x3F800000U), 1.0f);
    lh_test_check_float_eq(test, lh_math_float_from_bits(0xC0000000U), -2.0f);
    lh_test_check_real_eq(test, lh_math_float_from_bits(0x00000000U), 0.0f);
}

lh_void
math_float_bits_the_round_trip_keeps_the_value(lh_test_t *test)
{
    const float values[] = {0.5f, 1.0f, 3.14159f, -17.25f, 1e-30f, 1e30f};

    for (lh_usize_t i_value = 0; i_value < sizeof(values) / sizeof(values[0]); ++i_value)
    {
        const float value = values[i_value];

        lh_test_at_real(test, value);
        lh_test_check_real_eq(test, lh_math_float_from_bits(lh_math_float_to_bits(value)), value);
    }
}

lh_void
math_float_bits_the_infinity_and_the_nan_are_what_the_format_says(lh_test_t *test)
{
    lh_test_check(test,
                  !lh_math_float_is_finite(lh_math_float_from_bits(LH_MATH_FLOAT_INFINITY_BITS)));
    lh_test_check(test, !lh_math_float_is_finite(lh_math_float_from_bits(LH_MATH_FLOAT_NAN_BITS)));
    lh_test_check_eq(test,
                     lh_math_float_to_bits(lh_math_float_from_bits(LH_MATH_FLOAT_INFINITY_BITS)),
                     LH_MATH_FLOAT_INFINITY_BITS);
    lh_test_check_eq(test, lh_math_float_to_bits(lh_math_float_from_bits(LH_MATH_FLOAT_NAN_BITS)),
                     LH_MATH_FLOAT_NAN_BITS);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(math_float_bits, the_bits_of_a_number_are_its_own),
    lh_test_entry_of(math_float_bits, a_number_comes_back_from_its_bits),
    lh_test_entry_of(math_float_bits, the_round_trip_keeps_the_value),
    lh_test_entry_of(math_float_bits, the_infinity_and_the_nan_are_what_the_format_says),
};

const lh_test_list_t lh_core_math_float_bits_tests = lh_test_list_initializer(entries);
