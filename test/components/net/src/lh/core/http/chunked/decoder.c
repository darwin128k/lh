/**
 * @file decoder.c
 * @brief Incremental chunked decoding across arbitrary input and output sizes.
 */

#include <lh/core/http/chunked/decoder.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_void
http_chunked_decoder_feed_decodes_one_byte_at_a_time_and_stops_before_next_message(lh_test_t *test)
{
    const char wire[] = "2\r\na\0\r\n2;z=1\r\nbc\r\n0\r\nX: y\r\n\r\nNEXT";
    const lh_usize_t size = sizeof(wire) - 1U;
    char line[32];
    lh_http_chunked_decoder_t decoder;
    lh_http_chunked_decoder_init(&decoder, line, sizeof(line), 4U, 64U);
    lh_test_string_t result;
    lh_test_string_clear(&result);
    lh_usize_t offset = 0U;
    lh_http_parse_status_t status = lh_http_parse_incomplete;
    while (offset < size && status == lh_http_parse_incomplete)
    {
        lh_str_view_t input;
        lh_str_view_init_by_size(&input, wire + offset, 1U);
        char output[1];
        lh_usize_t consumed = 0U;
        lh_usize_t written = 0U;
        status = lh_http_chunked_decoder_feed(&decoder, input, output, sizeof(output), &consumed,
                                              &written);
        lh_test_require_le(test, consumed, 1U);
        lh_test_require_le(test, written, 1U);
        lh_test_require(test, consumed || written);
        offset += consumed;
        if (written == 1U)
        {
            lh_test_string_append_char(&result, output[0]);
        }
    }
    lh_test_check_eq(test, status, lh_http_parse_complete);
    lh_test_check_strings_eq(test, result, lh_test_string_from_bytes("a\0bc", 4U));
    lh_test_check_text_eq(test, wire + offset, "NEXT");
    lh_test_check_eq(test, lh_http_chunked_decoder_get_decoded(&decoder), 4U);
}

lh_void
http_chunked_decoder_feed_resumes_when_output_is_full(lh_test_t *test)
{
    char line[16];
    lh_http_chunked_decoder_t decoder;
    lh_http_chunked_decoder_init(&decoder, line, sizeof(line), 10U, 64U);
    const lh_str_view_t wire = lh_str_view_lit("4\r\ndata\r\n0\r\n\r\n");
    lh_usize_t consumed = 0U, written = 0U;
    char output[4];
    lh_test_check_eq(test,
                     lh_http_chunked_decoder_feed(&decoder, wire, output, 2U, &consumed, &written),
                     lh_http_parse_incomplete);
    lh_test_check_eq(test, consumed, 5U);
    lh_test_check_eq(test, written, 2U);
    lh_str_view_t rest;
    lh_str_view_tail(&wire, consumed, &rest);
    lh_usize_t tail = 0U, more = 0U;
    lh_test_check_eq(test,
                     lh_http_chunked_decoder_feed(&decoder, rest, output + 2, 2U, &tail, &more),
                     lh_http_parse_complete);
    lh_test_check_eq(test, more, 2U);
    lh_test_check_chars_eq(test, output, 4U, "data");
}

lh_void
http_chunked_decoder_feed_enforces_body_metadata_and_line_limits(lh_test_t *test)
{
    char line[4];
    lh_http_chunked_decoder_t decoder;
    lh_http_chunked_decoder_init(&decoder, line, sizeof(line), 1U, 64U);
    lh_usize_t consumed = 0U, written = 0U;
    char output[8];
    lh_test_check_eq(test,
                     lh_http_chunked_decoder_feed(&decoder, lh_str_view_lit("2\r\nab\r\n0\r\n\r\n"),
                                                  output, sizeof(output), &consumed, &written),
                     lh_http_parse_error);
    lh_test_check_eq(test, written, 0U);
    lh_http_chunked_decoder_init(&decoder, line, sizeof(line), 8U, 3U);
    lh_test_check_eq(test,
                     lh_http_chunked_decoder_feed(&decoder, lh_str_view_lit("0\r\n\r\n"), output,
                                                  sizeof(output), &consumed, &written),
                     lh_http_parse_error);
    lh_http_chunked_decoder_init(&decoder, line, sizeof(line), 8U, 64U);
    lh_test_check_eq(test,
                     lh_http_chunked_decoder_feed(&decoder, lh_str_view_lit("00000\r\n"), output,
                                                  sizeof(output), &consumed, &written),
                     lh_http_parse_error);
    lh_test_check_eq(test,
                     lh_http_chunked_decoder_feed(&decoder, lh_str_view_lit(""), output,
                                                  sizeof(output), &consumed, &written),
                     lh_http_parse_error);
}

lh_void
http_chunked_decoder_finish_line_checks_invalid_state(lh_test_t *test)
{
    char line[8];
    lh_http_chunked_decoder_t decoder;
    lh_http_chunked_decoder_init(&decoder, line, sizeof(line), 8U, 64U);
    lh_test_check(test, !lh_http_chunked_decoder_try_finish_line(&decoder));
    lh_test_check_death(test, lh_http_chunked_decoder_finish_line(&decoder));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(http_chunked_decoder_feed,
                     decodes_one_byte_at_a_time_and_stops_before_next_message),
    lh_test_entry_of(http_chunked_decoder_feed, resumes_when_output_is_full),
    lh_test_entry_of(http_chunked_decoder_feed, enforces_body_metadata_and_line_limits),
    lh_test_entry_of(http_chunked_decoder_finish_line, checks_invalid_state),
};

const lh_test_list_t lh_core_http_chunked_decoder_tests = lh_test_list_initializer(entries);
