/**
 * @file adler.c
 * @brief Adler-32 test vectors.
 */

#include <string.h>

#include <lh/core/hash/adler.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
hash_adler32_standard_vectors_and_incremental_updates(lh_test_t *test)
{
    const char text[] = "Wikipedia";
    lh_test_check_eq(test, lh_hash_adler32(lh_null, 0U), LH_HASH_ADLER32_INITIAL);
    lh_test_check_eq(test, lh_hash_adler32(text, 9U), 0x11E60398U);
    const lh_u32_t first = lh_hash_adler32_update(LH_HASH_ADLER32_INITIAL, text, 4U);
    lh_test_check_eq(test, lh_hash_adler32_update(first, text + 4, 5U), 0x11E60398U);
    lh_test_check_eq(test, lh_hash_adler32_update(first, lh_null, 0U), first);
}

lh_void
hash_adler32_the_largest_bytes_do_not_overflow_a_block(lh_test_t *test)
{
    lh_byte_t bytes[3U * LH_HASH_ADLER32_BLOCK_MAX + 7U];

    memset(bytes, 0xFFU, sizeof(bytes));
    lh_u32_t low = 1U;
    lh_u32_t high = 0U;

    for (lh_usize_t i_byte = 0; i_byte < sizeof(bytes) / sizeof(bytes[0]); ++i_byte)
    {
        const lh_byte_t byte = bytes[i_byte];

        low = (low + byte) % LH_HASH_ADLER32_MODULUS;
        high = (high + low) % LH_HASH_ADLER32_MODULUS;
    }
    lh_test_check_eq(test, lh_hash_adler32(bytes, sizeof(bytes)), (high << 16U) | low);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(hash_adler32, standard_vectors_and_incremental_updates),
    lh_test_entry_of(hash_adler32, the_largest_bytes_do_not_overflow_a_block),
};

const lh_test_list_t lh_core_hash_adler_tests = lh_test_list_initializer(entries);
