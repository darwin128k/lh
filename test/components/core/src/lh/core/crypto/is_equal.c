#include <lh/core/crypto/is_equal.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
crypto_is_equal_same_bytes_are_equal(lh_test_t *test)
{
    const lh_byte_t a[5] = {1, 2, 3, 4, 5};
    const lh_byte_t b[5] = {1, 2, 3, 4, 5};
    lh_test_check(test, lh_crypto_is_equal(a, b, sizeof(a)));
}

lh_void
crypto_is_equal_any_one_different_byte_or_bit_makes_them_different(lh_test_t *test)
{
    const lh_byte_t a[32] = {0};
    for (int i = 0; i < 32; ++i)
    {
        for (int bit = 0; bit < 8; ++bit)
        {
            lh_byte_t b[32] = {0};
            b[i] = (lh_byte_t)(1u << bit);
            lh_test_at(test, i);
            lh_test_at(test, bit);
            lh_test_check(test, !lh_crypto_is_equal(a, b, sizeof(a)));
        }
    }
}

lh_void
crypto_is_equal_nothing_to_compare_is_equal(lh_test_t *test)
{
    lh_test_check(test, lh_crypto_is_equal(lh_null, lh_null, 0u));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(crypto_is_equal, same_bytes_are_equal),
    lh_test_entry_of(crypto_is_equal, any_one_different_byte_or_bit_makes_them_different),
    lh_test_entry_of(crypto_is_equal, nothing_to_compare_is_equal),
};

const lh_test_list_t lh_core_crypto_is_equal_tests = lh_test_list_initializer(entries);
