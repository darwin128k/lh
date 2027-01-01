#include <lh/core/str/format/ullong.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_void
str_ptr_format_ullong_formats_zero(lh_test_t *test)
{
    lh_char_t buf[LH_STR_FORMAT_ULLONG_DIGITS_MAX];
    lh_usize_t written = lh_str_ptr_format_ullong(0ULL, buf, sizeof(buf));
    lh_test_require_eq(test, written, 1U);
    lh_test_check_eq(test, buf[0], '0');
}

lh_void
str_ptr_format_ullong_delegates_small_values_to_uint(lh_test_t *test)
{
    lh_char_t buf[LH_STR_FORMAT_ULLONG_DIGITS_MAX];
    lh_usize_t written = lh_str_ptr_format_ullong(255ULL, buf, sizeof(buf));
    lh_test_require_eq(test, written, 3U);
    lh_test_check_chars_eq(test, buf, written, "255");
}

lh_void
str_ptr_format_ullong_pads_lower_nine_digit_chunks(lh_test_t *test)
{
    lh_char_t buf[LH_STR_FORMAT_ULLONG_DIGITS_MAX];
    lh_usize_t written = lh_str_ptr_format_ullong(1000000000ULL, buf, sizeof(buf));
    lh_test_require_eq(test, written, 10U);
    lh_test_check_chars_eq(test, buf, written, "1000000000");
}

lh_void
str_ptr_format_ullong_formats_full_64_bit_range(lh_test_t *test)
{
    lh_char_t buf[LH_STR_FORMAT_ULLONG_DIGITS_MAX];
    lh_usize_t written = lh_str_ptr_format_ullong(18446744073709551615ULL, buf, sizeof(buf));
    lh_test_require_eq(test, written, 20U);
    lh_test_check_chars_eq(test, buf, written, "18446744073709551615");
}

lh_void
str_ptr_format_ullong_returns_zero_when_buffer_too_small(lh_test_t *test)
{
    lh_char_t buf[4];
    lh_test_check_eq(test, lh_str_ptr_format_ullong(1000000000ULL, buf, sizeof(buf)), 0U);
}

lh_void
str_ptr_format_ullong_respects_every_buffer_boundary_for_the_maximum_value(lh_test_t *test)
{
    for (lh_usize_t capacity = 0U; capacity <= 20U; ++capacity)
    {
        lh_test_string_t buf = lh_test_string_from_char('#', 22U);
        const lh_usize_t written =
            lh_str_ptr_format_ullong(18446744073709551615ULL, &buf.data[1], capacity);
        lh_test_check_eq(test, written, capacity == 20U ? 20U : 0U);
        lh_test_check_eq(test, buf.data[0], '#');
        lh_test_check_eq(test, buf.data[capacity + 1U], '#');
        if (capacity == 20U)
        {
            lh_test_check_chars_eq(test, &buf.data[1], written, "18446744073709551615");
        }
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_ptr_format_ullong, formats_zero),
    lh_test_entry_of(str_ptr_format_ullong, delegates_small_values_to_uint),
    lh_test_entry_of(str_ptr_format_ullong, pads_lower_nine_digit_chunks),
    lh_test_entry_of(str_ptr_format_ullong, formats_full_64_bit_range),
    lh_test_entry_of(str_ptr_format_ullong, returns_zero_when_buffer_too_small),
    lh_test_entry_of(str_ptr_format_ullong, respects_every_buffer_boundary_for_the_maximum_value),
};

const lh_test_list_t lh_core_str_format_ullong_tests = lh_test_list_initializer(entries);
