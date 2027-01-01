#include <lh/core/str/format/uint.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
str_ptr_format_uint_formats_zero(lh_test_t *test)
{
    lh_char_t buf[16];
    lh_usize_t written = lh_str_ptr_format_uint(0U, buf, sizeof(buf));
    lh_test_require_eq(test, written, 1U);
    lh_test_check_eq(test, buf[0], '0');
}

lh_void
str_ptr_format_uint_formats_multi_digit(lh_test_t *test)
{
    lh_char_t buf[16];
    lh_usize_t written = lh_str_ptr_format_uint(255U, buf, sizeof(buf));
    lh_test_require_eq(test, written, 3U);
    lh_test_check_chars_eq(test, buf, written, "255");
}

lh_void
str_ptr_format_uint_returns_zero_when_buffer_too_small(lh_test_t *test)
{
    lh_char_t buf[2];
    lh_test_check_eq(test, lh_str_ptr_format_uint(255U, buf, 2), 0U);
}

lh_void
str_ptr_format_uint_exact_fit_buffer_succeeds(lh_test_t *test)
{
    lh_char_t buf[3];
    lh_usize_t written = lh_str_ptr_format_uint(255U, buf, sizeof(buf));
    lh_test_require_eq(test, written, 3U);
    lh_test_check_chars_eq(test, buf, written, "255");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_ptr_format_uint, formats_zero),
    lh_test_entry_of(str_ptr_format_uint, formats_multi_digit),
    lh_test_entry_of(str_ptr_format_uint, returns_zero_when_buffer_too_small),
    lh_test_entry_of(str_ptr_format_uint, exact_fit_buffer_succeeds),
};

const lh_test_list_t lh_core_str_format_uint_tests = lh_test_list_initializer(entries);
