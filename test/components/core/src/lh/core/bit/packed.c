#include <lh/core/bit/packed.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
bit_packed_max_is_all_ones_of_the_width(lh_test_t *test)
{
    lh_test_check_eq(test, lh_bit_packed_max(1U), 1U);
    lh_test_check_eq(test, lh_bit_packed_max(4U), 15U);
    lh_test_check_eq(test, lh_bit_packed_max(8U), 255U);
}

lh_void
bit_packed_bytes_round_up_to_a_whole_byte(lh_test_t *test)
{
    lh_test_check_eq(test, lh_bit_packed_bytes(14U, 4U), 7U);
    lh_test_check_eq(test, lh_bit_packed_bytes(9U, 1U), 2U);
    lh_test_check_eq(test, lh_bit_packed_bytes(3U, 2U), 1U);
    lh_test_check_eq(test, lh_bit_packed_bytes(0U, 8U), 0U);
}

lh_void
bit_packed_get_reads_fields_high_bit_first(lh_test_t *test)
{
    const lh_byte_t row[] = {0xA5, 0x3C};

    lh_test_check_eq(test, lh_bit_packed_get(row, 0U, 1U), 1U);
    lh_test_check_eq(test, lh_bit_packed_get(row, 1U, 1U), 0U);
    lh_test_check_eq(test, lh_bit_packed_get(row, 9U, 1U), 0U);
    lh_test_check_eq(test, lh_bit_packed_get(row, 10U, 1U), 1U);
    lh_test_check_eq(test, lh_bit_packed_get(row, 0U, 2U), 2U);
    lh_test_check_eq(test, lh_bit_packed_get(row, 3U, 2U), 1U);
    lh_test_check_eq(test, lh_bit_packed_get(row, 0U, 4U), 0xAU);
    lh_test_check_eq(test, lh_bit_packed_get(row, 3U, 4U), 0xCU);
    lh_test_check_eq(test, lh_bit_packed_get(row, 1U, 8U), 0x3CU);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(bit_packed, max_is_all_ones_of_the_width),
    lh_test_entry_of(bit_packed, bytes_round_up_to_a_whole_byte),
    lh_test_entry_of(bit_packed, get_reads_fields_high_bit_first),
};

const lh_test_list_t lh_core_bit_packed_tests = lh_test_list_initializer(entries);
