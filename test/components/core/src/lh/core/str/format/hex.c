#include <lh/core/str/format/hex.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
str_ptr_format_hex_formats_zero(lh_test_t *test)
{
    lh_char_t buf[16];
    lh_usize_t written = lh_str_ptr_format_hex(0U, lh_bool_false, buf, sizeof(buf));
    lh_test_require_eq(test, written, 1U);
    lh_test_check_eq(test, buf[0], '0');
}

lh_void
str_ptr_format_hex_formats_lowercase(lh_test_t *test)
{
    lh_char_t buf[16];
    lh_usize_t written = lh_str_ptr_format_hex(0xDEADBEEFU, lh_bool_false, buf, sizeof(buf));
    lh_test_require_eq(test, written, 8U);
    lh_test_check_chars_eq(test, buf, written, "deadbeef");
}

lh_void
str_ptr_format_hex_formats_uppercase(lh_test_t *test)
{
    lh_char_t buf[16];
    lh_usize_t written = lh_str_ptr_format_hex(0xDEADBEEFU, lh_bool_true, buf, sizeof(buf));
    lh_test_require_eq(test, written, 8U);
    lh_test_check_chars_eq(test, buf, written, "DEADBEEF");
}

lh_void
str_ptr_format_hex_returns_zero_when_buffer_too_small(lh_test_t *test)
{
    lh_char_t buf[16];
    lh_test_check_eq(test, lh_str_ptr_format_hex(256U, lh_bool_false, buf, 2), 0U);
}

lh_void
str_ptr_format_hex_bytes_writes_two_characters_per_byte(lh_test_t *test)
{
    const lh_byte_t bytes[3] = {0x0aU, 0x1bU, 0x2cU};
    lh_char_t buf[8];

    lh_test_check_eq(
        test, lh_str_ptr_format_hex_bytes(bytes, sizeof bytes, buf, sizeof buf, lh_bool_false), 6U);
    lh_test_check_text_eq(test, buf, "0a1b2c");
}

lh_void
str_ptr_format_hex_bytes_writes_uppercase_digits(lh_test_t *test)
{
    const lh_byte_t bytes[2] = {0xdeU, 0xadU};
    lh_char_t buf[8];

    lh_test_check_eq(
        test, lh_str_ptr_format_hex_bytes(bytes, sizeof bytes, buf, sizeof buf, lh_bool_true), 4U);
    lh_test_check_text_eq(test, buf, "DEAD");
}

lh_void
str_ptr_format_hex_bytes_cuts_at_a_byte_boundary(lh_test_t *test)
{
    const lh_byte_t bytes[2] = {0xabU, 0xcdU};
    lh_char_t buf[4];

    /* Room for one byte and the terminator: the second byte does not fit. */
    lh_test_check_eq(
        test, lh_str_ptr_format_hex_bytes(bytes, sizeof bytes, buf, sizeof buf, lh_bool_false), 2U);
    lh_test_check_text_eq(test, buf, "ab");
}

lh_void
str_ptr_format_hex_bytes_returns_zero_for_nothing_to_write(lh_test_t *test)
{
    const lh_byte_t bytes[1] = {0x00U};
    lh_char_t buf[4];

    lh_test_check_eq(test, lh_str_ptr_format_hex_bytes(bytes, 0U, buf, sizeof buf, lh_bool_false),
                     0U);
    lh_test_check_eq(test, lh_str_ptr_format_hex_bytes(lh_null, 1U, buf, sizeof buf, lh_bool_false),
                     0U);
}

lh_void
str_ptr_format_hex_ullong_keeps_the_low_half_zero_padded(lh_test_t *test)
{
    char buf[17] = {0};

    lh_test_check_eq(test, lh_str_ptr_format_hex_ullong(0x1ULL, lh_bool_false, buf, 16U), 1U);
    lh_test_check_text_eq(test, buf, "1");
    lh_test_check_eq(test, lh_str_ptr_format_hex_ullong(0x100000002ULL, lh_bool_false, buf, 16U),
                     9U);
    buf[9] = 0;
    lh_test_check_text_eq(test, buf, "100000002");
    lh_test_check_eq(
        test, lh_str_ptr_format_hex_ullong(0xFFFFFFFFFFFFFFFFULL, lh_bool_true, buf, 16U), 16U);
    buf[16] = 0;
    lh_test_check_text_eq(test, buf, "FFFFFFFFFFFFFFFF");
    lh_test_check_eq(test, lh_str_ptr_format_hex_ullong(0x100000000ULL, lh_bool_false, buf, 8U),
                     0U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_ptr_format_hex, formats_zero),
    lh_test_entry_of(str_ptr_format_hex, formats_lowercase),
    lh_test_entry_of(str_ptr_format_hex, formats_uppercase),
    lh_test_entry_of(str_ptr_format_hex, returns_zero_when_buffer_too_small),
    lh_test_entry_of(str_ptr_format_hex_bytes, writes_two_characters_per_byte),
    lh_test_entry_of(str_ptr_format_hex_bytes, writes_uppercase_digits),
    lh_test_entry_of(str_ptr_format_hex_bytes, cuts_at_a_byte_boundary),
    lh_test_entry_of(str_ptr_format_hex_bytes, returns_zero_for_nothing_to_write),
    lh_test_entry_of(str_ptr_format_hex_ullong, keeps_the_low_half_zero_padded),
};

const lh_test_list_t lh_core_str_format_hex_tests = lh_test_list_initializer(entries);
