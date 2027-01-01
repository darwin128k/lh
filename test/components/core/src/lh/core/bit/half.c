#include <lh/core/bit/half.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
util_bit_half_make_u64_joins_high_and_low(lh_test_t *test)
{
    lh_test_check_eq(test, lh_bit_make_u64(0x01234567u, 0x89ABCDEFu), 0x0123456789ABCDEFULL);
    lh_test_check_eq(test, lh_bit_make_u64(0u, 0xFFFFFFFFu), 0x00000000FFFFFFFFULL);
    lh_test_check_eq(test, lh_bit_make_u64(0xFFFFFFFFu, 0u), 0xFFFFFFFF00000000ULL);
}

lh_void
util_bit_half_get_high_and_low_split(lh_test_t *test)
{
    lh_test_check_eq(test, lh_bit_get_high_u32(0x0123456789ABCDEFULL), 0x01234567u);
    lh_test_check_eq(test, lh_bit_get_low_u32(0x0123456789ABCDEFULL), 0x89ABCDEFu);
}

lh_void
util_bit_half_split_then_make_round_trips(lh_test_t *test)
{
    const lh_u64_t x = 0xFEDCBA9876543210ULL;
    lh_test_check_eq(test, lh_bit_make_u64(lh_bit_get_high_u32(x), lh_bit_get_low_u32(x)), x);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(util_bit_half, make_u64_joins_high_and_low),
    lh_test_entry_of(util_bit_half, get_high_and_low_split),
    lh_test_entry_of(util_bit_half, split_then_make_round_trips),
};

const lh_test_list_t lh_core_bit_half_tests = lh_test_list_initializer(entries);
