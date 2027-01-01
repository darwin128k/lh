#include <lh/core/numeric/limits.h>
#include <lh/core/str/format/sint.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
str_ptr_format_sint_formats_zero(lh_test_t *test)
{
    lh_char_t buf[16];
    lh_usize_t written = lh_str_ptr_format_sint(0, buf, sizeof(buf));
    lh_test_require_eq(test, written, 1U);
    lh_test_check_eq(test, buf[0], '0');
}

lh_void
str_ptr_format_sint_formats_positive(lh_test_t *test)
{
    lh_char_t buf[16];
    lh_usize_t written = lh_str_ptr_format_sint(255, buf, sizeof(buf));
    lh_test_require_eq(test, written, 3U);
    lh_test_check_chars_eq(test, buf, written, "255");
}

lh_void
str_ptr_format_sint_formats_negative(lh_test_t *test)
{
    lh_char_t buf[16];
    lh_usize_t written = lh_str_ptr_format_sint(-255, buf, sizeof(buf));
    lh_test_require_eq(test, written, 4U);
    lh_test_check_chars_eq(test, buf, written, "-255");
}

lh_void
str_ptr_format_sint_formats_sint_min_without_overflow(lh_test_t *test)
{
    lh_char_t buf[16];
    lh_usize_t written = lh_str_ptr_format_sint(LH_SINT_T_MIN, buf, sizeof(buf));
    lh_test_require_eq(test, written, 11U);
    lh_test_check_chars_eq(test, buf, written, "-2147483648");
}

lh_void
str_ptr_format_sint_returns_zero_when_buffer_too_small_for_sign(lh_test_t *test)
{
    lh_char_t buf[1];
    lh_test_check_eq(test, lh_str_ptr_format_sint(-5, buf, 0), 0U);
}

lh_void
str_ptr_format_sint_returns_zero_when_buffer_too_small_for_digits(lh_test_t *test)
{
    lh_char_t buf[16];
    lh_test_check_eq(test, lh_str_ptr_format_sint(-255, buf, 2), 0U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_ptr_format_sint, formats_zero),
    lh_test_entry_of(str_ptr_format_sint, formats_positive),
    lh_test_entry_of(str_ptr_format_sint, formats_negative),
    lh_test_entry_of(str_ptr_format_sint, formats_sint_min_without_overflow),
    lh_test_entry_of(str_ptr_format_sint, returns_zero_when_buffer_too_small_for_sign),
    lh_test_entry_of(str_ptr_format_sint, returns_zero_when_buffer_too_small_for_digits),
};

const lh_test_list_t lh_core_str_format_sint_tests = lh_test_list_initializer(entries);
