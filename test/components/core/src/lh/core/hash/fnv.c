#include <lh/core/hash/fnv.h>
#include <lh/core/null.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* Reference values from the FNV authors' test suite (FNV-1a, 32-bit). */
lh_void
hash_fnv1a_32_known_vectors(lh_test_t *test)
{
    lh_test_check_eq(test, lh_hash_fnv1a_32(lh_null, 0U), 0x811C9DC5U);
    lh_test_check_eq(test, lh_hash_fnv1a_32((char *)("a"), 1U), 0xE40C292CU);
    lh_test_check_eq(test, lh_hash_fnv1a_32((char *)("foobar"), 6U), 0xBF9CF968U);
}

lh_void
hash_fnv1a_32_empty_is_the_offset_basis(lh_test_t *test)
{
    lh_test_check_eq(test, lh_hash_fnv1a_32(lh_null, 0U), LH_HASH_FNV1A_32_OFFSET);
    lh_test_check_eq(test, lh_hash_fnv1a_32_update(123U, lh_null, 0U), 123U);
}

lh_void
hash_fnv1a_32_update_continues_where_it_stopped(lh_test_t *test)
{
    const lh_u32_t head = lh_hash_fnv1a_32((char *)("foo"), 3U);

    lh_test_check_eq(test, lh_hash_fnv1a_32_update(head, (char *)("bar"), 3U),
                     lh_hash_fnv1a_32((char *)("foobar"), 6U));
}

lh_void
hash_fnv1a_32_byte_is_one_step(lh_test_t *test)
{
    lh_test_check_eq(test, lh_hash_fnv1a_32_byte(LH_HASH_FNV1A_32_OFFSET, 'a'),
                     lh_hash_fnv1a_32((char *)("a"), 1U));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(hash_fnv1a_32, known_vectors),
    lh_test_entry_of(hash_fnv1a_32, empty_is_the_offset_basis),
    lh_test_entry_of(hash_fnv1a_32, update_continues_where_it_stopped),
    lh_test_entry_of(hash_fnv1a_32, byte_is_one_step),
};

const lh_test_list_t lh_core_hash_fnv_tests = lh_test_list_initializer(entries);
