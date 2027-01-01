#include <lh/config.h>
#include <lh/core/math.h>
#include <lh/core/numeric/float.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

lh_void
math_scalar_is_int(lh_test_t *test)
{
    lh_test_check(test,
                  _Generic((lh_math_scalar_t)0, lh_int_t: lh_bool_true, default: lh_bool_false));
    lh_test_check_eq(test, lh_math_scalar(3.9), 3);
    lh_test_check_eq(test, lh_math_scalar(-2), -2);
}

lh_void
math_fscalar_is_float(lh_test_t *test)
{
    lh_test_check(test,
                  _Generic((lh_math_fscalar_t)0, lh_float_t: lh_bool_true, default: lh_bool_false));
    lh_test_check_float_eq(test, lh_math_fscalar(3.9), 3.9f);
    lh_test_check_float_eq(test, lh_math_fscalar(-2), -2.f);
}

/* -- floor_div / floor_mod ------------------------------------------------- */

lh_void
math_floor_div_rounds_toward_negative_infinity(lh_test_t *test)
{
    lh_test_check_eq(test, lh_math_floor_div(7, 2), 3);
    lh_test_check_eq(test, lh_math_floor_div(-7, 2), -4);
    lh_test_check_eq(test, lh_math_floor_div(-6, 2), -3);
    lh_test_check_eq(test, lh_math_floor_div(6, 2), 3);
}

lh_void
math_floor_div_s32_rounds_like_the_64_bit_one(lh_test_t *test)
{
    for (lh_s32_t a = -20; a <= 20; ++a)
    {
        const lh_s32_t bs[] = {-7, -3, -1, 1, 2, 8};

        for (lh_usize_t i_b = 0; i_b < sizeof(bs) / sizeof(bs[0]); ++i_b)
        {
            const lh_s32_t b = bs[i_b];

            lh_test_at(test, a);
            lh_test_at(test, b);
            lh_test_check_eq(test, lh_math_floor_div_s32(a, b), lh_math_floor_div(a, b));
        }
    }
    lh_test_check_eq(test, lh_math_floor_div_s32(-32768 - 320, 8), -4136);
}

lh_void
math_floor_mod_always_has_sign_of_divisor(lh_test_t *test)
{
    lh_test_check_eq(test, lh_math_floor_mod(7, 2), 1);
    lh_test_check_eq(test, lh_math_floor_mod(-7, 2), 1);
    lh_test_check_eq(test, lh_math_floor_mod(-6, 2), 0);
}

/* -- div_round / div_ceil -------------------------------------------------- */

lh_void
math_div_round_half_up_non_negative(lh_test_t *test)
{
    lh_test_check_eq(test, lh_math_div_round(0U, 3U), 0U);
    lh_test_check_eq(test, lh_math_div_round(1U, 3U), 0U);
    lh_test_check_eq(test, lh_math_div_round(2U, 3U), 1U);
    lh_test_check_eq(test, lh_math_div_round(10, 4), 3);
    lh_test_check_eq(test, lh_math_div_round(255 * 128, 256), 128);
}

lh_void
math_div_ceil_round_up_non_negative(lh_test_t *test)
{
    lh_test_check_eq(test, lh_math_div_ceil(0U, 8U), 0U);
    lh_test_check_eq(test, lh_math_div_ceil(1U, 8U), 1U);
    lh_test_check_eq(test, lh_math_div_ceil(8U, 8U), 1U);
    lh_test_check_eq(test, lh_math_div_ceil(9U, 8U), 2U);
    lh_test_check_eq(test, lh_math_div_ceil(56U, 8U), 7U);
    lh_test_check_eq(test, lh_math_div_ceil(10, 4), 3);
    lh_test_check_eq(test, lh_math_div_ceil(12, 4), 3);
    lh_test_check_eq(test, lh_math_div_ceil(7, 1), 7);
}

/* -- add_over_max_exclusive ------------------------------------------------ */

lh_void
math_add_over_max_exclusive_unsigned_no_overflow(lh_test_t *test)
{
    lh_test_check(test, !lh_math_add_over_max_exclusive(2u, 1u, 5u)); // 3 < 5
    lh_test_check(test, !lh_math_add_over_max_exclusive(4u, 1u, 5u)); // 5 == 5, exclusive: ok
    lh_test_check(test, !lh_math_add_over_max_exclusive(0u, 0u, 5u)); // b=0: guard false
}

lh_void
math_add_over_max_exclusive_unsigned_overflow(lh_test_t *test)
{
    lh_test_check(test, lh_math_add_over_max_exclusive(5u, 1u, 5u)); // 6 > 5
    lh_test_check(test, lh_math_add_over_max_exclusive(3u, 3u, 5u)); // 6 > 5
}

lh_void
math_add_over_max_exclusive_unsigned_b_exceeds_max(lh_test_t *test)
{
    lh_test_check(test, lh_math_add_over_max_exclusive(0u, 3u, 2u)); // b > max: 3 > 2
    lh_test_check(test, lh_math_add_over_max_exclusive(1u, 3u, 2u)); // b > max: 4 > 2
    lh_test_check(test, lh_math_add_over_max_exclusive(0u, 1u, 0u)); // b > max=0: 1 > 0
}

lh_void
math_add_over_max_exclusive_signed_negative_range_no_overflow(lh_test_t *test)
{
    lh_test_check(test, !lh_math_add_over_max_exclusive(-7, 1, -2)); // -6 < -2
    lh_test_check(test, !lh_math_add_over_max_exclusive(-3, 1, -2)); // -2 == -2, exclusive: ok
}

lh_void
math_add_over_max_exclusive_signed_negative_range_overflow(lh_test_t *test)
{
    lh_test_check(test, lh_math_add_over_max_exclusive(-3, 2, -2)); // -1 > -2
    lh_test_check(test, lh_math_add_over_max_exclusive(-2, 1, -2)); // -1 > -2
}

/* -- add_over_max_inclusive ------------------------------------------------ */

lh_void
math_add_over_max_inclusive_unsigned_no_overflow(lh_test_t *test)
{
    lh_test_check(test, !lh_math_add_over_max_inclusive(2u, 1u, 5u)); // 3 < 5
    lh_test_check(test, !lh_math_add_over_max_inclusive(3u, 1u, 5u)); // 4 < 5
}

lh_void
math_add_over_max_inclusive_unsigned_at_boundary(lh_test_t *test)
{
    lh_test_check(test, lh_math_add_over_max_inclusive(4u, 1u, 5u)); // 5 >= 5, inclusive: overflow
    lh_test_check(test, lh_math_add_over_max_inclusive(5u, 0u, 5u)); // b=0: a >= max
}

lh_void
math_add_over_max_inclusive_unsigned_overflow(lh_test_t *test)
{
    lh_test_check(test, lh_math_add_over_max_inclusive(5u, 1u, 5u)); // 6 >= 5
}

lh_void
math_add_over_max_inclusive_unsigned_b_exceeds_max(lh_test_t *test)
{
    lh_test_check(test, lh_math_add_over_max_inclusive(0u, 3u, 2u)); // b > max: 3 >= 2
    lh_test_check(test, lh_math_add_over_max_inclusive(1u, 3u, 2u)); // b > max: 4 >= 2
    lh_test_check(test, lh_math_add_over_max_inclusive(0u, 1u, 0u)); // b > max=0: 1 >= 0
}

lh_void
math_add_over_max_inclusive_signed_negative_range_no_overflow(lh_test_t *test)
{
    lh_test_check(test, !lh_math_add_over_max_inclusive(-7, 1, -2)); // -6 < -2
    lh_test_check(test, !lh_math_add_over_max_inclusive(-4, 1, -2)); // -3 < -2
}

lh_void
math_add_over_max_inclusive_signed_negative_range_overflow(lh_test_t *test)
{
    lh_test_check(test, lh_math_add_over_max_inclusive(-3, 1, -2)); // -2 >= -2, inclusive
    lh_test_check(test, lh_math_add_over_max_inclusive(-3, 2, -2)); // -1 >= -2
}

/* -- add_below_min_exclusive ----------------------------------------------- */

lh_void
math_add_below_min_exclusive_signed_no_underflow(lh_test_t *test)
{
    lh_test_check(test, !lh_math_add_below_min_exclusive(-7, -2, -10)); // -9 > -10
    lh_test_check(test, !lh_math_add_below_min_exclusive(-9, -1, -10)); // -10 == -10, exclusive: ok
    lh_test_check(test, !lh_math_add_below_min_exclusive(-7, 1, -10));  // b>0: guard false
}

lh_void
math_add_below_min_exclusive_signed_underflow(lh_test_t *test)
{
    lh_test_check(test, lh_math_add_below_min_exclusive(-9, -2, -10));  // -11 < -10
    lh_test_check(test, lh_math_add_below_min_exclusive(-10, -1, -10)); // -11 < -10
}

lh_void
math_add_below_min_exclusive_signed_positive_range(lh_test_t *test)
{
    lh_test_check(test, !lh_math_add_below_min_exclusive(5, -2, 3)); // 3 == 3, exclusive: ok
    lh_test_check(test, lh_math_add_below_min_exclusive(5, -3, 3));  // 2 < 3
}

/* -- add_below_min_inclusive ----------------------------------------------- */

lh_void
math_add_below_min_inclusive_signed_no_underflow(lh_test_t *test)
{
    lh_test_check(test, !lh_math_add_below_min_inclusive(-7, -2, -10)); // -9 > -10
    lh_test_check(test, !lh_math_add_below_min_inclusive(-7, 1, -10));  // b>0: guard false
}

lh_void
math_add_below_min_inclusive_signed_at_boundary(lh_test_t *test)
{
    lh_test_check(test, lh_math_add_below_min_inclusive(-9, -1, -10)); // -10 <= -10, inclusive
    lh_test_check(test, lh_math_add_below_min_inclusive(-10, 0, -10)); // b=0: a <= min
}

lh_void
math_add_below_min_inclusive_signed_underflow(lh_test_t *test)
{
    lh_test_check(test, lh_math_add_below_min_inclusive(-9, -2, -10));  // -11 < -10
    lh_test_check(test, lh_math_add_below_min_inclusive(-10, -1, -10)); // -11 < -10
}

lh_void
math_add_below_min_inclusive_signed_positive_range(lh_test_t *test)
{
    lh_test_check(test, !lh_math_add_below_min_inclusive(5, -1, 3)); // 4 > 3
    lh_test_check(test, lh_math_add_below_min_inclusive(5, -2, 3));  // 3 <= 3, inclusive
    lh_test_check(test, lh_math_add_below_min_inclusive(5, -3, 3));  // 2 < 3
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(math_scalar, is_int),
    lh_test_entry_of(math_fscalar, is_float),
    lh_test_entry_of(math_floor_div, rounds_toward_negative_infinity),
    lh_test_entry_of(math_floor_div_s32, rounds_like_the_64_bit_one),
    lh_test_entry_of(math_floor_mod, always_has_sign_of_divisor),
    lh_test_entry_of(math_div_round, half_up_non_negative),
    lh_test_entry_of(math_div_ceil, round_up_non_negative),
    lh_test_entry_of(math_add_over_max_exclusive, unsigned_no_overflow),
    lh_test_entry_of(math_add_over_max_exclusive, unsigned_overflow),
    lh_test_entry_of(math_add_over_max_exclusive, unsigned_b_exceeds_max),
    lh_test_entry_of(math_add_over_max_exclusive, signed_negative_range_no_overflow),
    lh_test_entry_of(math_add_over_max_exclusive, signed_negative_range_overflow),
    lh_test_entry_of(math_add_over_max_inclusive, unsigned_no_overflow),
    lh_test_entry_of(math_add_over_max_inclusive, unsigned_at_boundary),
    lh_test_entry_of(math_add_over_max_inclusive, unsigned_overflow),
    lh_test_entry_of(math_add_over_max_inclusive, unsigned_b_exceeds_max),
    lh_test_entry_of(math_add_over_max_inclusive, signed_negative_range_no_overflow),
    lh_test_entry_of(math_add_over_max_inclusive, signed_negative_range_overflow),
    lh_test_entry_of(math_add_below_min_exclusive, signed_no_underflow),
    lh_test_entry_of(math_add_below_min_exclusive, signed_underflow),
    lh_test_entry_of(math_add_below_min_exclusive, signed_positive_range),
    lh_test_entry_of(math_add_below_min_inclusive, signed_no_underflow),
    lh_test_entry_of(math_add_below_min_inclusive, signed_at_boundary),
    lh_test_entry_of(math_add_below_min_inclusive, signed_underflow),
    lh_test_entry_of(math_add_below_min_inclusive, signed_positive_range),
};

const lh_test_list_t lh_core_math_tests = lh_test_list_initializer(entries);
