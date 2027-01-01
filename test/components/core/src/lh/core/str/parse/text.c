#include <string.h>

#include <lh/core/str/format/text.h>
#include <lh/core/str/parse/text.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_usize_t
text_parse(lh_str_cptr str, lh_str_cptr fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    lh_usize_t consumed = lh_str_ptr_parse_text_v(str, strlen(str), fmt, args);
    va_end(args);
    return consumed;
}

lh_void
str_ptr_parse_text_parses_unsigned_dotted(lh_test_t *test)
{
    lh_uint_t a = 0;
    lh_uint_t b = 0;
    lh_uint_t c = 0;
    lh_uint_t d = 0;
    lh_test_check_eq(test, text_parse("192.168.0.1", "%u.%u.%u.%u", &a, &b, &c, &d), 11U);
    lh_test_check_eq(test, a, 192U);
    lh_test_check_eq(test, b, 168U);
    lh_test_check_eq(test, c, 0U);
    lh_test_check_eq(test, d, 1U);
}

lh_void
str_ptr_parse_text_parses_signed_and_hex(lh_test_t *test)
{
    lh_sint_t s = 0;
    lh_uint_t h = 0;
    lh_test_check_eq(test, text_parse("-42 0xAB", "%d 0x%X", &s, &h), 8U);
    lh_test_check_eq(test, s, -42);
    lh_test_check_eq(test, h, 0xABU);
}

lh_void
str_ptr_parse_text_parses_char(lh_test_t *test)
{
    lh_char_t ch = 0;
    lh_test_check_eq(test, text_parse("x", "%c", &ch), 1U);
    lh_test_check_eq(test, ch, 'x');
}

lh_void
str_ptr_parse_text_parses_string_until_literal(lh_test_t *test)
{
    lh_uint_t port = 0;
    lh_char_t buf[16];
    lh_test_check_eq(test, text_parse("id:7", "%s:%u", buf, sizeof(buf), &port), 4U);
    lh_test_check_chars_eq(test, buf, 2, "id");
    lh_test_check_eq(test, port, 7U);
}

lh_void
str_ptr_parse_text_parses_percent_literal(lh_test_t *test)
{
    lh_uint_t n = 0;
    lh_test_check_eq(test, text_parse("100%", "100%%"), 4U);
    lh_test_check_eq(test, text_parse("42%", "%u%%", &n), 3U);
    lh_test_check_eq(test, n, 42U);
}

lh_void
str_ptr_parse_text_rejects_leading_zeros_on_integers(lh_test_t *test)
{
    lh_uint_t n = 0;
    lh_test_check_eq(test, text_parse("00042", "%u", &n), 0U);
}

lh_void
str_ptr_parse_text_rejects_mismatched_literal(lh_test_t *test)
{
    lh_uint_t n = 0;
    lh_test_check_eq(test, text_parse("192:168", "%u.%u", &n, &n), 0U);
}

lh_void
str_ptr_parse_text_rejects_unknown_conversion(lh_test_t *test)
{
    lh_uint_t n = 0;
    lh_test_check_eq(test, text_parse("1", "%q", &n), 0U);
}

lh_void
str_ptr_parse_text_roundtrip_with_format(lh_test_t *test)
{
    lh_char_t formatted[32];
    lh_usize_t written =
        lh_str_ptr_format_text(formatted, sizeof(formatted), "%s:%u", "host", 27015U);
    lh_test_require_gt(test, written, 0U);

    lh_uint_t port = 0;
    lh_char_t host[16];
    lh_test_check_eq(test,
                     lh_str_ptr_parse_text(formatted, written, "%s:%u", host, sizeof(host), &port),
                     written);
    lh_test_check_chars_eq(test, host, 4, "host");
    lh_test_check_eq(test, port, 27015U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_ptr_parse_text, parses_unsigned_dotted),
    lh_test_entry_of(str_ptr_parse_text, parses_signed_and_hex),
    lh_test_entry_of(str_ptr_parse_text, parses_char),
    lh_test_entry_of(str_ptr_parse_text, parses_string_until_literal),
    lh_test_entry_of(str_ptr_parse_text, parses_percent_literal),
    lh_test_entry_of(str_ptr_parse_text, rejects_leading_zeros_on_integers),
    lh_test_entry_of(str_ptr_parse_text, rejects_mismatched_literal),
    lh_test_entry_of(str_ptr_parse_text, rejects_unknown_conversion),
    lh_test_entry_of(str_ptr_parse_text, roundtrip_with_format),
};

const lh_test_list_t lh_core_str_parse_text_tests = lh_test_list_initializer(entries);
