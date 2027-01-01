#include <lh/core/str/format/sllong.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
sllong_format(lh_sllong_t value)
{
    lh_char_t buf[32];
    const lh_usize_t written = lh_str_ptr_format_sllong(value, buf, sizeof(buf));
    return lh_test_string_from_bytes(buf, written);
}

lh_void
str_ptr_format_sllong_formats_zero_positive_and_negative(lh_test_t *test)
{
    lh_test_check_string_eq(test, sllong_format(0), "0");
    lh_test_check_string_eq(test, sllong_format(15169), "15169");
    lh_test_check_string_eq(test, sllong_format(-42), "-42");
}

lh_void
str_ptr_format_sllong_formats_both_ends_of_the_range(lh_test_t *test)
{
    lh_test_check_string_eq(test, sllong_format(LH_SLLONG_T_MAX), "9223372036854775807");
    lh_test_check_string_eq(test, sllong_format(LH_SLLONG_T_MIN), "-9223372036854775808");
}

lh_void
str_ptr_format_sllong_writes_nothing_when_it_does_not_fit(lh_test_t *test)
{
    lh_char_t buf[3];
    lh_test_check_eq(test, lh_str_ptr_format_sllong(-123, buf, sizeof(buf)), 0U);
    lh_test_check_eq(test, lh_str_ptr_format_sllong(-12, buf, sizeof(buf)), 3U);
    lh_test_check_eq(test, lh_str_ptr_format_sllong(-1, buf, 0U), 0U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_ptr_format_sllong, formats_zero_positive_and_negative),
    lh_test_entry_of(str_ptr_format_sllong, formats_both_ends_of_the_range),
    lh_test_entry_of(str_ptr_format_sllong, writes_nothing_when_it_does_not_fit),
};

const lh_test_list_t lh_core_str_format_sllong_tests = lh_test_list_initializer(entries);
