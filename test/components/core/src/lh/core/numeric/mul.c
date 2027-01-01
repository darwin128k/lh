#include <lh/core/numeric/mul.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/random.h>

lh_void
numeric_mul_u16_full_keeps_every_bit(lh_test_t *test)
{
    lh_test_check_eq(test, lh_numeric_mul_u16_full(0U, 0xFFFFU), 0u);
    lh_test_check_eq(test, lh_numeric_mul_u16_full(3U, 5U), 15u);
    lh_test_check_eq(test, lh_numeric_mul_u16_full(0xFFFFU, 0xFFFFU), 0xFFFE0001u);
}

lh_void
numeric_mul_usize_matches_ordinary_multiply_across_widths(lh_test_t *test)
{
    lh_test_check_eq(test, lh_numeric_mul_usize(0U, 0xFFFFU), 0u);
    lh_test_check_eq(test, lh_numeric_mul_usize(12U, 20U), 240u);
    lh_test_check_eq(test, lh_numeric_mul_usize(0xFFFFU, 0xFFFFU), 0xFFFE0001u);
    lh_test_check_eq(test, lh_numeric_mul_usize(70000U, 3U), 210000u);
}

lh_void
numeric_mul_s16_full_keeps_every_bit_and_the_sign(lh_test_t *test)
{
    lh_test_check_eq(test, lh_numeric_mul_s16_full(-3, 5), -15);
    lh_test_check_eq(test, lh_numeric_mul_s16_full(-255, -255), 65025);
    lh_test_check_eq(test, lh_numeric_mul_s16_full(-32768, -32768), 1073741824);
    lh_test_check_eq(test, lh_numeric_mul_s16_full(-32768, 32767), -1073709056);
}

lh_void
numeric_mul_u64_full_small_and_extreme_products(lh_test_t *test)
{
    lh_u64_t high = 7U;

    lh_test_check_eq(test, lh_numeric_mul_u64_full(0U, ~0ULL, &high), 0U);
    lh_test_check_eq(test, high, 0U);
    lh_test_check_eq(test, lh_numeric_mul_u64_full(3U, 5U, &high), 15U);
    lh_test_check_eq(test, high, 0U);
    /* (2^64 - 1)^2 = 2^128 - 2^65 + 1 */
    lh_test_check_eq(test, lh_numeric_mul_u64_full(~0ULL, ~0ULL, &high), 1U);
    lh_test_check_eq(test, high, ~0ULL - 1U);
    lh_test_check_eq(test, lh_numeric_mul_u64_full(1ULL << 63, 2U, &high), 0U);
    lh_test_check_eq(test, high, 1U);
}

lh_void
numeric_mul_u64_full_halves_agree_with_the_fast_path(lh_test_t *test)
{
    lh_test_random_t random;

    lh_test_random_init(&random, 20261022U);
    for (int i = 0; i < 100000; ++i)
    {
        const lh_u64_t a = lh_test_random_next(&random) >> (lh_test_random_next(&random) % 64U);
        const lh_u64_t b = lh_test_random_next(&random) >> (lh_test_random_next(&random) % 64U);
        lh_u64_t high_fast = 0U;
        lh_u64_t high_halves = 0U;
        const lh_u64_t low_fast = lh_numeric_mul_u64_full(a, b, &high_fast);
        const lh_u64_t low_halves = lh_numeric_mul_u64_full_halves(a, b, &high_halves);

        lh_test_at(test, a);
        lh_test_at(test, b);
        lh_test_require_eq(test, low_fast, low_halves);
        lh_test_at(test, a);
        lh_test_at(test, b);
        lh_test_require_eq(test, high_fast, high_halves);
#if defined(__SIZEOF_INT128__)
        const unsigned __int128 product = (unsigned __int128)a * b;
        lh_test_require_eq(test, high_halves, (lh_u64_t)(product >> 64));
        lh_test_require_eq(test, low_halves, (lh_u64_t)product);
#endif
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(numeric_mul_u16_full, keeps_every_bit),
    lh_test_entry_of(numeric_mul_usize, matches_ordinary_multiply_across_widths),
    lh_test_entry_of(numeric_mul_s16_full, keeps_every_bit_and_the_sign),
    lh_test_entry_of(numeric_mul_u64_full, small_and_extreme_products),
    lh_test_entry_of(numeric_mul_u64_full, halves_agree_with_the_fast_path),
};

const lh_test_list_t lh_core_numeric_mul_tests = lh_test_list_initializer(entries);
