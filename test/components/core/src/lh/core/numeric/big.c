#include <lh/core/numeric/big.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
numeric_big_shifts_multiplies_compares_and_subtracts_across_words(lh_test_t *test)
{
    lh_numeric_big_t a;

    lh_numeric_big_set_u32(&a, 3U);
    lh_numeric_big_shl(&a, 40); // 3 << 40: word 1 holds 3 << 8
    lh_test_check_eq(test, lh_numeric_big_get_word(&a, 0), 0U);
    lh_test_check_eq(test, lh_numeric_big_get_word(&a, 1), 3U << 8);

    lh_numeric_big_t b;
    lh_numeric_big_set_u32(&b, 0xFFFFFFFFU);
    lh_numeric_big_mul_u32(&b, 0x100U); // carries into word 1
    lh_test_check_eq(test, lh_numeric_big_get_word(&b, 0), 0xFFFFFF00U);
    lh_test_check_eq(test, lh_numeric_big_get_word(&b, 1), 0xFFU);

    lh_test_check_gt(test, lh_numeric_big_compare(&a, &b), 0);
    lh_test_check_lt(test, lh_numeric_big_compare(&b, &a), 0);
    lh_test_check_eq(test, lh_numeric_big_compare(&a, &a), 0);

    lh_numeric_big_sub(&a, &b); // 0x30000000000 - 0xFFFFFFFF00 = 0x2000000100, with a borrow
    lh_test_check_eq(test, lh_numeric_big_get_word(&a, 0), 0x100U);
    lh_test_check_eq(test, lh_numeric_big_get_word(&a, 1), 0x200U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(numeric_big, shifts_multiplies_compares_and_subtracts_across_words),
};

const lh_test_list_t lh_core_numeric_big_tests = lh_test_list_initializer(entries);
