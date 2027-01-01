#include <lh/core/numeric/parse/bytes.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
numeric_parse_bytes_unpacks_four_bytes_high_first(lh_test_t *test)
{
    lh_byte_t out[4] = {0, 0, 0, 0};
    lh_numeric_parse_bytes(0x11558880u, out, 4);
    lh_test_check_eq(test, out[0], 0x11);
    lh_test_check_eq(test, out[1], 0x55);
    lh_test_check_eq(test, out[2], 0x88);
    lh_test_check_eq(test, out[3], 0x80);
}

lh_void
numeric_parse_bytes_unpacks_three_bytes_from_low_width(lh_test_t *test)
{
    lh_byte_t out[3] = {0, 0, 0};
    lh_numeric_parse_bytes(0x115588u, out, 3);
    lh_test_check_eq(test, out[0], 0x11);
    lh_test_check_eq(test, out[1], 0x55);
    lh_test_check_eq(test, out[2], 0x88);
}

lh_void
numeric_parse_bytes_unpacks_one_byte(lh_test_t *test)
{
    lh_byte_t out = 0;
    lh_numeric_parse_bytes(0xABu, lh_addr_of(out), 1);
    lh_test_check_eq(test, out, 0xAB);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(numeric_parse_bytes, unpacks_four_bytes_high_first),
    lh_test_entry_of(numeric_parse_bytes, unpacks_three_bytes_from_low_width),
    lh_test_entry_of(numeric_parse_bytes, unpacks_one_byte),
};

const lh_test_list_t lh_core_numeric_parse_bytes_tests = lh_test_list_initializer(entries);
