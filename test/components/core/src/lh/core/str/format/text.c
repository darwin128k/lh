#include <lh/core/str/format/text.h>
#include <lh/core/util/str/ptr.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
text_format(lh_str_cptr fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    lh_char_t buf[128];
    lh_usize_t written = lh_str_ptr_format_text_v(buf, sizeof(buf), fmt, args);
    va_end(args);
    return lh_test_string_from_bytes(buf, written);
}

lh_void
str_ptr_format_text_copies_plain_text(lh_test_t *test)
{
    lh_test_check_string_eq(test, text_format("hello"), "hello");
}

lh_void
str_ptr_format_text_formats_percent_literal(lh_test_t *test)
{
    lh_test_check_string_eq(test, text_format("100%%"), "100%");
}

lh_void
str_ptr_format_text_formats_char(lh_test_t *test)
{
    lh_test_check_string_eq(test, text_format("[%c]", 'x'), "[x]");
}

lh_void
str_ptr_format_text_formats_string(lh_test_t *test)
{
    lh_test_check_string_eq(test, text_format("hi %s!", "there"), "hi there!");
}

lh_void
str_ptr_format_text_formats_string_with_precision(lh_test_t *test)
{
    lh_test_check_string_eq(test, text_format("%.3s", "abcdef"), "abc");
}

lh_void
str_ptr_format_text_formats_unsigned(lh_test_t *test)
{
    lh_test_check_string_eq(test, text_format("%u", 27015U), "27015");
}

lh_void
str_ptr_format_text_formats_signed_negative(lh_test_t *test)
{
    lh_test_check_string_eq(test, text_format("%d", -42), "-42");
}

lh_void
str_ptr_format_text_formats_hex_lower_and_upper(lh_test_t *test)
{
    lh_test_check_string_eq(test, text_format("%x %X", 0xABu, 0xABu), "ab AB");
}

lh_void
str_ptr_format_text_zero_pads_width(lh_test_t *test)
{
    lh_test_check_string_eq(test, text_format("%05u", 42U), "00042");
}

lh_void
str_ptr_format_text_zero_pads_negative_keeps_sign_first(lh_test_t *test)
{
    lh_test_check_string_eq(test, text_format("%05d", -42), "-0042");
}

lh_void
str_ptr_format_text_left_justifies_with_spaces(lh_test_t *test)
{
    lh_test_check_string_eq(test, text_format("[%-5d]", 42), "[42   ]");
}

lh_void
str_ptr_format_text_right_justifies_with_spaces_by_default(lh_test_t *test)
{
    lh_test_check_string_eq(test, text_format("[%5d]", 42), "[   42]");
}

lh_void
str_ptr_format_text_combines_multiple_conversions(lh_test_t *test)
{
    lh_test_check_string_eq(test, text_format("%s:%u (0x%X)", "192.168.0.1", 27015U, 27015U),
                            "192.168.0.1:27015 (0x6987)");
}

lh_void
str_ptr_format_text_returns_zero_on_buffer_too_small(lh_test_t *test)
{
    lh_char_t buf[3];
    lh_usize_t written = lh_str_ptr_format_text(buf, sizeof(buf), "%u", 12345U);
    lh_test_check_eq(test, written, 0U);
}

lh_void
str_ptr_format_text_returns_zero_on_width_overflow(lh_test_t *test)
{
    lh_char_t buf[64];
    lh_usize_t written = lh_str_ptr_format_text(buf, sizeof(buf), "%99999999999999999999d", 1);
    lh_test_check_eq(test, written, 0U);
}

lh_void
str_ptr_format_text_returns_zero_on_precision_overflow(lh_test_t *test)
{
    lh_char_t buf[64];
    lh_usize_t written = lh_str_ptr_format_text(buf, sizeof(buf), "%.99999999999999999999s", "hi");
    lh_test_check_eq(test, written, 0U);
}

lh_void
str_ptr_format_text_returns_zero_on_unknown_conversion(lh_test_t *test)
{
    lh_char_t buf[16];
    lh_usize_t written = lh_str_ptr_format_text(buf, sizeof(buf), "%q", 1);
    lh_test_check_eq(test, written, 0U);
}

lh_void
str_ptr_format_text_variadic_wrapper_matches_v(lh_test_t *test)
{
    lh_char_t buf[32];
    lh_usize_t written = lh_str_ptr_format_text(buf, sizeof(buf), "%s-%u", "id", 7U);
    lh_test_require_eq(test, written, 4U);
    lh_test_check_chars_eq(test, buf, written, "id-7");
}

lh_void
str_ptr_format_text_size_counts_without_writing(lh_test_t *test)
{
    lh_test_check_eq(test, lh_str_ptr_format_text_size("%s-%u", "id", 7U), 4U);
    lh_test_check_eq(test, lh_str_ptr_format_text_size(""), 0U);
    lh_test_check_eq(test, lh_str_ptr_format_text_size("%q", 1), LH_STR_PTR_INVALID);
}

lh_void
str_format_cstr_writes_the_text_and_its_nul(lh_test_t *test)
{
    char text[16] = "xxxxxxxxxxxxxxx";

    lh_test_check_eq(test, lh_str_ptr_format_cstr(text, sizeof(text), "%s=%d", "a", 42), 4U);
    lh_test_check_text_eq(test, text, "a=42");
}

lh_void
str_format_cstr_a_result_that_does_not_fit_leaves_it_empty(lh_test_t *test)
{
    char text[5] = "xxxx";

    /* Five characters need six bytes with the NUL. */
    lh_test_check_eq(test, lh_str_ptr_format_cstr(text, sizeof(text), "%s", "hello"), 0U);
    lh_test_check_text_eq(test, text, "");
    lh_test_check_eq(test, lh_str_ptr_format_cstr(text, sizeof(text), "%s", "hell"), 4U);
    lh_test_check_text_eq(test, text, "hell");
}

lh_void
str_ptr_format_text_formats_length_modifiers(lh_test_t *test)
{
    lh_test_check_string_eq(test, text_format("%ld|%lu", -5L, 7UL), "-5|7");
    lh_test_check_string_eq(test, text_format("%lld|%llu", -9000000000LL, 18000000000ULL),
                            "-9000000000|18000000000");
    lh_test_check_string_eq(test, text_format("%llx|%llX", 0x1ffffffffULL, 0xabcdef0123ULL),
                            "1ffffffff|ABCDEF0123");
    lh_test_check_string_eq(test, text_format("%hd|%hhu", -1, 300), "-1|44");
    lh_test_check_string_eq(test, text_format("%zu|%jd", (lh_usize_t)42, (long long)-3), "42|-3");
    lh_test_check_string_eq(test, text_format("%5ld|%-4lu|", 12L, 3UL), "   12|3   |");
}

lh_void
str_ptr_format_text_formats_fixed_reals_and_pointers(lh_test_t *test)
{
    lh_test_check_string_eq(test, text_format("%f", 1.5), "1.500000");
    lh_test_check_string_eq(test, text_format("%.2f|%.0F", 3.14159, 2.5), "3.14|3");
    lh_test_check_string_eq(test, text_format("%8.3f", -1.25), "  -1.250");
    lh_test_check_string_eq(test, text_format("%p", (lh_void *)0x1234), "0x1234");
}

lh_test_string_t
format_cut(lh_usize_t room, lh_str_cptr fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    lh_char_t buf[32];
    const lh_usize_t written = lh_str_ptr_format_text_cut_v(buf, room, fmt, args);
    va_end(args);
    return lh_test_string_from_bytes(buf, written);
}

lh_test_string_t
format_cstr_cut(lh_test_t *test, lh_usize_t room, lh_str_cptr fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    lh_char_t buf[32];
    const lh_usize_t written = lh_str_ptr_format_cstr_cut_v(buf, room, fmt, args);
    va_end(args);
    lh_test_check_eq(test, buf[written], '\0');
    return lh_test_string_from(buf);
}

lh_void
str_ptr_format_text_cut_writes_a_result_that_fits_whole(lh_test_t *test)
{
    lh_test_check_string_eq(test, format_cut(32U, "id=%d %s", 42, "ok"), "id=42 ok");
}

lh_void
str_ptr_format_text_cut_cuts_literals_values_and_padding_at_the_room(lh_test_t *test)
{
    lh_test_check_string_eq(test, format_cut(5U, "hello world"), "hello");
    lh_test_check_string_eq(test, format_cut(6U, "id=%d!", 123456), "id=123");
    lh_test_check_string_eq(test, format_cut(4U, "[%5s]", "ab"), "[   ");
    lh_test_check_string_eq(test, format_cut(4U, "[%-5s]", "ab"), "[ab ");
    lh_test_check_string_eq(test, format_cut(3U, "%05d", -42), "-00");
    lh_test_check_string_eq(test, format_cut(0U, "x"), "");
}

lh_void
str_ptr_format_text_cut_a_malformed_mask_writes_nothing(lh_test_t *test)
{
    lh_test_check_string_eq(test, format_cut(32U, "bad %y"), "");
}

lh_void
str_ptr_format_cstr_cut_keeps_the_nul_after_the_cut(lh_test_t *test)
{
    lh_test_check_string_eq(test, format_cstr_cut(test, 6U, "id=%d", 123456), "id=12");
    lh_test_check_string_eq(test, format_cstr_cut(test, 32U, "%s", "whole"), "whole");
    lh_test_check_string_eq(test, format_cstr_cut(test, 1U, "%s", "gone"), "");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_ptr_format_text, copies_plain_text),
    lh_test_entry_of(str_ptr_format_text, formats_percent_literal),
    lh_test_entry_of(str_ptr_format_text, formats_char),
    lh_test_entry_of(str_ptr_format_text, formats_string),
    lh_test_entry_of(str_ptr_format_text, formats_string_with_precision),
    lh_test_entry_of(str_ptr_format_text, formats_unsigned),
    lh_test_entry_of(str_ptr_format_text, formats_signed_negative),
    lh_test_entry_of(str_ptr_format_text, formats_hex_lower_and_upper),
    lh_test_entry_of(str_ptr_format_text, zero_pads_width),
    lh_test_entry_of(str_ptr_format_text, zero_pads_negative_keeps_sign_first),
    lh_test_entry_of(str_ptr_format_text, left_justifies_with_spaces),
    lh_test_entry_of(str_ptr_format_text, right_justifies_with_spaces_by_default),
    lh_test_entry_of(str_ptr_format_text, combines_multiple_conversions),
    lh_test_entry_of(str_ptr_format_text, returns_zero_on_buffer_too_small),
    lh_test_entry_of(str_ptr_format_text, returns_zero_on_width_overflow),
    lh_test_entry_of(str_ptr_format_text, returns_zero_on_precision_overflow),
    lh_test_entry_of(str_ptr_format_text, returns_zero_on_unknown_conversion),
    lh_test_entry_of(str_ptr_format_text, variadic_wrapper_matches_v),
    lh_test_entry_of(str_ptr_format_text_size, counts_without_writing),
    lh_test_entry_of(str_format_cstr, writes_the_text_and_its_nul),
    lh_test_entry_of(str_format_cstr, a_result_that_does_not_fit_leaves_it_empty),
    lh_test_entry_of(str_ptr_format_text, formats_length_modifiers),
    lh_test_entry_of(str_ptr_format_text, formats_fixed_reals_and_pointers),
    lh_test_entry_of(str_ptr_format_text_cut, writes_a_result_that_fits_whole),
    lh_test_entry_of(str_ptr_format_text_cut, cuts_literals_values_and_padding_at_the_room),
    lh_test_entry_of(str_ptr_format_text_cut, a_malformed_mask_writes_nothing),
    lh_test_entry_of(str_ptr_format_cstr_cut, keeps_the_nul_after_the_cut),
};

const lh_test_list_t lh_core_str_format_text_tests = lh_test_list_initializer(entries);
