/**
 * @file chunked.c
 * @brief Chunked body parsing, validation and in-place decoding.
 */

#include <lh/core/http/chunked.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_void
http_chunked_are_extensions_valid_handles_tokens_quoted_values_and_whitespace(lh_test_t *test)
{
    lh_test_check(test, lh_http_chunked_are_extensions_valid(lh_str_view_lit("")));
    lh_test_check(
        test, lh_http_chunked_are_extensions_valid(lh_str_view_lit(";x; a = token; q=\"a\\\"b\"")));
    lh_test_check(test, !lh_http_chunked_are_extensions_valid(lh_str_view_lit(";=x")));
    lh_test_check(test,
                  !lh_http_chunked_are_extensions_valid(lh_str_view_lit(";x=\"unterminated")));
    lh_test_check(test, !lh_http_chunked_are_extensions_valid(lh_str_view_lit(";x=")));
    lh_test_check(test, !lh_http_chunked_are_extensions_valid(lh_str_view_lit(";x ")));
}

lh_void
http_chunked_parse_size_checks_size_extensions_and_overflow(lh_test_t *test)
{
    lh_test_check_eq(test, lh_http_chunked_parse_size(lh_str_view_lit("aF;x=y")), 175U);
    lh_usize_t size = 9U;
    lh_test_check(test, !lh_http_chunked_try_parse_size(lh_str_view_lit(""), &size));
    lh_test_check(test, !lh_http_chunked_try_parse_size(lh_str_view_lit("1g"), &size));
    lh_test_check(test, !lh_http_chunked_try_parse_size(
                            lh_str_view_lit("ffffffffffffffffffffffffffffffff"), &size));
    lh_test_check_eq(test, size, 9U);
    lh_test_check_death(test, lh_http_chunked_parse_size(lh_str_view_lit("q")));
}

lh_void
http_chunked_parse_part_reports_data_range_and_rejects_bad_delimiter(lh_test_t *test)
{
    lh_usize_t data = 9U, length = 9U, next = 9U;
    lh_test_check_eq(
        test, lh_http_chunked_parse_part(lh_str_view_lit("3\r\nab"), 0U, &data, &length, &next),
        lh_http_parse_incomplete);
    lh_test_check_eq(test, data, 9U);
    lh_test_check_eq(
        test, lh_http_chunked_parse_part(lh_str_view_lit("3\r\nabcX"), 0U, &data, &length, &next),
        lh_http_parse_error);
    lh_test_check_eq(
        test, lh_http_chunked_parse_part(lh_str_view_lit("3\r\nabc\r"), 0U, &data, &length, &next),
        lh_http_parse_incomplete);
    lh_test_check_eq(
        test, lh_http_chunked_parse_part(lh_str_view_lit("3\r\nabcXX"), 0U, &data, &length, &next),
        lh_http_parse_error);
    lh_test_check_eq(
        test,
        lh_http_chunked_parse_part(lh_str_view_lit("3\r\nabc\r\n"), 0U, &data, &length, &next),
        lh_http_parse_complete);
    lh_test_check_eq(test, data, 3U);
    lh_test_check_eq(test, length, 3U);
    lh_test_check_eq(test, next, 8U);
}

lh_void
http_chunked_parse_trailers_validates_fields_and_preserves_outputs_on_failure(lh_test_t *test)
{
    lh_usize_t next = 99U;
    lh_test_check_eq(
        test, lh_http_chunked_parse_trailers(lh_str_view_lit("X: yes\r\n\r\nTAIL"), 0U, &next),
        lh_http_parse_complete);
    lh_test_check_eq(test, next, 10U);
    next = 99U;
    lh_test_check_eq(test, lh_http_chunked_parse_trailers(lh_str_view_lit("X: yes\r\n"), 0U, &next),
                     lh_http_parse_incomplete);
    lh_test_check_eq(test, next, 99U);
    lh_test_check_eq(
        test, lh_http_chunked_parse_trailers(lh_str_view_lit("bad field\r\n\r\n"), 0U, &next),
        lh_http_parse_error);
    lh_test_check_eq(test, next, 99U);
}

lh_void
http_chunked_scan_handles_partial_input_trailers_and_following_bytes(lh_test_t *test)
{
    const char *const input = "4\r\nWiki\r\n5;ext=ok\r\npedia\r\n0\r\nX-Trailer: yes\r\n\r\nNEXT";
    const lh_usize_t expected = lh_test_text_get_size(input) - 4U;
    for (lh_usize_t n = 0U; lh_math_lt(n, expected); n = lh_math_add_one(n))
    {
        lh_str_view_t view;
        lh_str_view_init_by_size(&view, input, n);
        lh_usize_t consumed = 99U, decoded = 99U;
        lh_test_at(test, n);
        lh_test_check_eq(test, lh_http_chunked_scan(view, &consumed, &decoded),
                         lh_http_parse_incomplete);
        lh_test_check_eq(test, consumed, 99U);
        lh_test_check_eq(test, decoded, 99U);
    }
    lh_str_view_t view;
    lh_str_view_init_by_size(&view, input, lh_test_text_get_size(input));
    lh_usize_t consumed = 0U, decoded = 0U;
    lh_test_check_eq(test, lh_http_chunked_scan(view, &consumed, &decoded), lh_http_parse_complete);
    lh_test_check_eq(test, consumed, expected);
    lh_test_check_eq(test, decoded, 9U);
    lh_test_check_eq(
        test,
        lh_http_chunked_scan(lh_str_view_lit("0\r\nbad trailer\r\n\r\n"), &consumed, &decoded),
        lh_http_parse_error);
}

lh_void
http_chunked_decode_compacts_binary_data_only_after_complete_validation(lh_test_t *test)
{
    char input[] = "2\r\na\0\r\n2\r\nbc\r\n0\r\n\r\nTAIL";
    const lh_usize_t size = sizeof(input) - 1U;
    lh_usize_t consumed = 17U, decoded = 17U;
    const lh_test_string_t original = lh_test_string_from_bytes(input, size);
    lh_test_check_eq(test, lh_http_chunked_decode(input, 5U, &consumed, &decoded),
                     lh_http_parse_incomplete);
    lh_test_check_strings_eq(test, lh_test_string_from_bytes(input, size), original);
    lh_test_check_eq(test, consumed, 17U);
    lh_test_check_eq(test, decoded, 17U);
    lh_test_require_eq(test, lh_http_chunked_decode(input, size, &consumed, &decoded),
                       lh_http_parse_complete);
    lh_test_check_eq(test, consumed, 19U);
    lh_test_check_eq(test, decoded, 4U);
    lh_test_check_strings_eq(test, lh_test_string_from_bytes(input, decoded),
                             lh_test_string_from_bytes("a\0bc", 4U));
    lh_test_check_text_eq(test, input + consumed, "TAIL");
}

lh_void
http_chunked_decode_rejects_invalid_framing_without_modifying_input(lh_test_t *test)
{
    const char *cases[] = {"1\r\naXX0\r\n\r\n", "0\r\nBad trailer\r\n\r\n",
                           "1;bad=\r\na\r\n0\r\n\r\n", "0\n\n"};
    for (lh_usize_t i_value = 0; i_value < sizeof(cases) / sizeof(cases[0]); ++i_value)
    {
        const char *value = cases[i_value];

        lh_test_string_t input = lh_test_string_from(value);
        lh_usize_t consumed = 42U;
        lh_usize_t decoded = 42U;
        lh_test_check_eq(test, lh_http_chunked_decode(input.data, input.size, &consumed, &decoded),
                         lh_http_parse_error);
        lh_test_check_string_eq(test, input, value);
        lh_test_check_eq(test, consumed, 42U);
        lh_test_check_eq(test, decoded, 42U);
    }
}

lh_void
http_chunked_decode_accepts_empty_body(lh_test_t *test)
{
    char input[] = "0\r\n\r\n";
    lh_usize_t consumed = 0U;
    lh_usize_t decoded = 99U;
    lh_test_check_eq(test, lh_http_chunked_decode(input, sizeof(input) - 1U, &consumed, &decoded),
                     lh_http_parse_complete);
    lh_test_check_eq(test, consumed, 5U);
    lh_test_check_eq(test, decoded, 0U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(http_chunked_are_extensions_valid,
                     handles_tokens_quoted_values_and_whitespace),
    lh_test_entry_of(http_chunked_parse_size, checks_size_extensions_and_overflow),
    lh_test_entry_of(http_chunked_parse_part, reports_data_range_and_rejects_bad_delimiter),
    lh_test_entry_of(http_chunked_parse_trailers,
                     validates_fields_and_preserves_outputs_on_failure),
    lh_test_entry_of(http_chunked_scan, handles_partial_input_trailers_and_following_bytes),
    lh_test_entry_of(http_chunked_decode, compacts_binary_data_only_after_complete_validation),
    lh_test_entry_of(http_chunked_decode, rejects_invalid_framing_without_modifying_input),
    lh_test_entry_of(http_chunked_decode, accepts_empty_body),
};

const lh_test_list_t lh_core_http_chunked_tests = lh_test_list_initializer(entries);
