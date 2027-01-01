#include <lh/core/bit/reverse.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
util_bit_reverse_mirrors_low_bits_within_width(lh_test_t *test)
{
    lh_test_check_eq(test, lh_bit_reverse_u32(0x1u, 1U), 0x1u);
    lh_test_check_eq(test, lh_bit_reverse_u32(0x1u, 5U), 0x10u);
    lh_test_check_eq(test, lh_bit_reverse_u32(0x6u, 3U), 0x3u);
    lh_test_check_eq(test, lh_bit_reverse_u32(0x30u, 8U), 0x0Cu);
}

lh_void
util_bit_reverse_drops_bits_above_width_and_handles_zero_and_full_width(lh_test_t *test)
{
    lh_test_check_eq(test, lh_bit_reverse_u32(0xF1u, 4U), 0x8u);
    lh_test_check_eq(test, lh_bit_reverse_u32(0xFFFFFFFFu, 0U), 0x0u);
    lh_test_check_eq(test, lh_bit_reverse_u32(0x00000001u, 32U), 0x80000000u);
    lh_test_check_eq(test, lh_bit_reverse_u32(lh_bit_reverse_u32(0x12345678u, 32U), 32U),
                     0x12345678u);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(util_bit_reverse, mirrors_low_bits_within_width),
    lh_test_entry_of(util_bit_reverse, drops_bits_above_width_and_handles_zero_and_full_width),
};

const lh_test_list_t lh_core_bit_reverse_tests = lh_test_list_initializer(entries);
