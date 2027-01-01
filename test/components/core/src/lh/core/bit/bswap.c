#include <lh/core/bit/bswap.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
util_bit_bswap_u16_reverses_bytes(lh_test_t *test)
{
    lh_test_check_eq(test, lh_bit_bswap_u16(0x1234u), 0x3412u);
}

lh_void
util_bit_bswap_u32_reverses_bytes(lh_test_t *test)
{
    lh_test_check_eq(test, lh_bit_bswap_u32(0x12345678u), 0x78563412u);
}

lh_void
util_bit_bswap_u64_reverses_bytes(lh_test_t *test)
{
    lh_test_check_eq(test, lh_bit_bswap_u64(0x0123456789ABCDEFULL), 0xEFCDAB8967452301ULL);
}

lh_void
util_bit_bswap_is_its_own_inverse(lh_test_t *test)
{
    lh_test_check_eq(test, lh_bit_bswap_u16(lh_bit_bswap_u16(0xABCDu)), 0xABCDu);
    lh_test_check_eq(test, lh_bit_bswap_u32(lh_bit_bswap_u32(0xAABBCCDDu)), 0xAABBCCDDu);
    lh_test_check_eq(test, lh_bit_bswap_u64(lh_bit_bswap_u64(0x1122334455667788ULL)),
                     0x1122334455667788ULL);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(util_bit_bswap, u16_reverses_bytes),
    lh_test_entry_of(util_bit_bswap, u32_reverses_bytes),
    lh_test_entry_of(util_bit_bswap, u64_reverses_bytes),
    lh_test_entry_of(util_bit_bswap, is_its_own_inverse),
};

const lh_test_list_t lh_core_bit_bswap_tests = lh_test_list_initializer(entries);
