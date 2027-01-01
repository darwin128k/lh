#include <lh/core/size/limits.h>
#include <lh/core/str/format/bytes.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
str_ptr_format_bytes_hex_formats_lowercase(lh_test_t *test)
{
    const lh_byte_t data[] = {0xDE, 0xAD};
    lh_char_t buf[8];
    lh_usize_t written =
        lh_str_ptr_format_bytes_hex((lh_byte_t *)data, 2, lh_bool_false, buf, sizeof(buf));
    lh_test_require_eq(test, written, 4U);
    lh_test_check_chars_eq(test, buf, written, "dead");
}

lh_void
str_ptr_format_bytes_hex_formats_uppercase(lh_test_t *test)
{
    const lh_byte_t data[] = {0xDE, 0xAD};
    lh_char_t buf[8];
    lh_usize_t written =
        lh_str_ptr_format_bytes_hex((lh_byte_t *)data, 2, lh_bool_true, buf, sizeof(buf));
    lh_test_require_eq(test, written, 4U);
    lh_test_check_chars_eq(test, buf, written, "DEAD");
}

lh_void
str_ptr_format_bytes_hex_returns_zero_when_buffer_too_small(lh_test_t *test)
{
    const lh_byte_t data[] = {0x00};
    lh_char_t buf[8];
    lh_test_check_eq(test, lh_str_ptr_format_bytes_hex((lh_byte_t *)data, 1, lh_bool_false, buf, 1),
                     0U);
}

lh_void
str_ptr_format_bytes_hex_dump_writes_offset_and_bytes(lh_test_t *test)
{
    const lh_byte_t data[] = {0x00, 0x11};
    lh_char_t buf[64];
    lh_usize_t written =
        lh_str_ptr_format_bytes_hex_dump((lh_byte_t *)data, 2, lh_bool_false, buf, sizeof(buf));
    lh_test_require_ne(test, written, 0U);
    lh_test_check_chars_eq(test, buf, written, "00000000: 00 11 \n");
}

lh_void
str_ptr_format_bytes_hex_dump_size_matches_what_the_dump_writes(lh_test_t *test)
{
    lh_byte_t data[40];
    char str[256];
    for (lh_usize_t n = 1; n <= sizeof(data); ++n)
    {
        for (lh_usize_t i = 0; i < n; ++i)
        {
            data[i] = (lh_byte_t)i;
        }
        const lh_usize_t size = lh_str_ptr_format_bytes_hex_dump_size(n);
        lh_test_at(test, n);
        lh_test_check_eq(
            test, lh_str_ptr_format_bytes_hex_dump(data, n, lh_bool_false, str, sizeof(str)), size);
        lh_test_at(test, n);
        lh_test_check_eq(test, lh_str_ptr_format_bytes_hex_dump(data, n, lh_bool_false, str, size),
                         size);
        lh_test_at(test, n);
        lh_test_check_eq(
            test, lh_str_ptr_format_bytes_hex_dump(data, n, lh_bool_false, str, size - 1), 0u);
    }
}

lh_void
str_ptr_format_bytes_hex_dump_size_known_values(lh_test_t *test)
{
    lh_test_check_eq(test, lh_str_ptr_format_bytes_hex_dump_size(0), 0u);
    lh_test_check_eq(test, lh_str_ptr_format_bytes_hex_dump_size(1), 8u + 2u + 3u + 1u);
    lh_test_check_eq(test, lh_str_ptr_format_bytes_hex_dump_size(16), 8u + 2u + 48u + 1u);
    lh_test_check_eq(test, lh_str_ptr_format_bytes_hex_dump_size(17),
                     (8u + 2u + 48u + 1u) + (8u + 2u + 3u + 1u));
}

lh_void
str_ptr_format_bytes_hex_dump_size_overflow_is_zero(lh_test_t *test)
{
    lh_test_check_eq(test, lh_str_ptr_format_bytes_hex_dump_size(LH_USIZE_T_MAX), 0u);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_ptr_format_bytes_hex, formats_lowercase),
    lh_test_entry_of(str_ptr_format_bytes_hex, formats_uppercase),
    lh_test_entry_of(str_ptr_format_bytes_hex, returns_zero_when_buffer_too_small),
    lh_test_entry_of(str_ptr_format_bytes_hex_dump, writes_offset_and_bytes),
    lh_test_entry_of(str_ptr_format_bytes_hex_dump_size, matches_what_the_dump_writes),
    lh_test_entry_of(str_ptr_format_bytes_hex_dump_size, known_values),
    lh_test_entry_of(str_ptr_format_bytes_hex_dump_size, overflow_is_zero),
};

const lh_test_list_t lh_core_str_format_bytes_tests = lh_test_list_initializer(entries);
