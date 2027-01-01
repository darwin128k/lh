/**
 * @file crc.c
 * @brief Reflected CRC and gzip CRC-32 test vectors.
 */

#include <lh/core/hash/crc.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
hash_crc32_standard_vectors_and_incremental_updates(lh_test_t *test)
{
    const char text[] = "123456789";
    lh_test_check_eq(test, lh_hash_crc32(lh_null, 0U), 0U);
    lh_test_check_eq(test, lh_hash_crc32(text, 9U), 0xCBF43926U);
    const lh_u32_t first = lh_hash_crc32_update(0U, text, 4U);
    lh_test_check_eq(test, lh_hash_crc32_update(first, text + 4, 5U), 0xCBF43926U);
    lh_test_check_eq(test, lh_hash_crc32_update(first, lh_null, 0U), first);
}

lh_void
hash_crc_reflected_modbus_check_vector_and_byte_step(lh_test_t *test)
{
    const char text[] = "123456789";
    lh_test_check_eq(test, lh_hash_crc_reflected_update(0xFFFFU, text, 9U, 0xA001U), 0x4B37U);
    lh_test_check_eq(test, lh_hash_crc_reflected_byte(0xFFFFU, '1', 0xA001U),
                     lh_hash_crc_reflected_update(0xFFFFU, text, 1U, 0xA001U));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(hash_crc32, standard_vectors_and_incremental_updates),
    lh_test_entry_of(hash_crc_reflected, modbus_check_vector_and_byte_step),
};

const lh_test_list_t lh_core_hash_crc_tests = lh_test_list_initializer(entries);
