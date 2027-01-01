#include <string.h>

#include <lh/core/http/parser.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_str_view_t
view(const char *text, lh_usize_t size)
{
    lh_str_view_t result = lh_str_view_initializer(text, size);
    return result;
}

lh_void
check_view(lh_test_t *test, lh_str_view_t value, const char *text)
{
    lh_test_check_string_eq(test, lh_test_string_from_bytes(value.begin, value.size), text);
}

lh_void
http_header_find_matches_case_insensitively_and_returns_first(lh_test_t *test)
{
    const lh_str_view_t first = view("X-Test", 6);
    const lh_str_view_t second = view("x-test", 6);
    const lh_str_view_t search = view("x-TeSt", 6);
    const lh_str_view_t absent = view("missing", 7);

    lh_http_header_t headers[2];
    lh_http_header_set_name(&headers[0], first);
    lh_http_header_set_name(&headers[1], second);
    lh_test_check_eq(test, lh_http_header_find(headers, 2, &search), &headers[0]);
    lh_test_check_eq(test, lh_http_header_find(headers, 2, &absent), lh_null);
    lh_test_check_eq(test, lh_http_header_find(lh_null, 0, &search), lh_null);
}

lh_void
http_parser_prefixes_complete_only_after_the_full_head(lh_test_t *test)
{
    const char *valid[] = {"GET / HTTP/1.0\r\n\r\n",
                           "HEAD /maps/test.bsp HTTP/1.1\r\nHost: example\r\n\r\n",
                           "CUSTOM! /a?x=1 HTTP/1.1\r\nX-A: one\r\nx-a: two\r\nEmpty:\r\n\r\n"};
    lh_http_parser_t parser;
    lh_http_parser_init(&parser);
    lh_http_request_t request;
    lh_http_header_t headers[4];
    for (unsigned i = 0; i < sizeof valid / sizeof valid[0]; ++i)
    {
        lh_test_at_text(test, valid[i]);
        lh_usize_t length = strlen(valid[i]);
        for (lh_usize_t prefix = 0; prefix < length; ++prefix)
        {
            lh_test_check_eq(
                test, lh_http_parser_request(&parser, view(valid[i], prefix), &request, headers, 4),
                lh_http_parse_incomplete);
            lh_test_check_eq(test, lh_http_parser_get_consumed(&parser), 0);
            lh_test_check_eq(test, lh_http_parser_get_error(&parser), lh_http_error_none);
        }
        lh_test_require_eq(
            test, lh_http_parser_request(&parser, view(valid[i], length), &request, headers, 4),
            lh_http_parse_complete);
        lh_test_check_eq(test, lh_http_parser_get_consumed(&parser), length);
    }
    lh_test_check_eq(test, request.header_count, 3);
    check_view(test, request.method, "CUSTOM!");
    check_view(test, headers[0].name, "X-A");
    check_view(test, headers[1].name, "x-a");
    check_view(test, headers[2].value, "");
    const char whitespace[] = "GET / HTTP/1.1\r\nX:\t  value\t \r\n\r\nBODY\0DATA";
    lh_test_require_eq(test,
                       lh_http_parser_request(&parser, view(whitespace, sizeof whitespace - 1),
                                              &request, headers, 4),
                       lh_http_parse_complete);
    check_view(test, headers[0].value, "value");
    lh_test_check_eq(test, lh_http_parser_get_consumed(&parser),
                     (lh_usize_t)(strstr(whitespace, "BODY") - whitespace));
    const char high_byte[] = "GET / HTTP/1.1\r\nX: \x80\xff\r\n\r\n";
    lh_test_require_eq(test,
                       lh_http_parser_request(&parser, view(high_byte, sizeof high_byte - 1),
                                              &request, headers, 4),
                       lh_http_parse_complete);
    lh_test_check_eq(test, headers[0].value.size, 2);
}

lh_void
http_parser_rejects_invalid_request_syntax(lh_test_t *test)
{
    const char *invalid[] = {"GET / HTTP/1.1\n\n",
                             "GET / HTTP/1.1\rX",
                             "GET\t/ HTTP/1.1\r\n\r\n",
                             "GET  / HTTP/1.1\r\n\r\n",
                             "GET /  HTTP/1.1\r\n\r\n",
                             "GE(T / HTTP/1.1\r\n\r\n",
                             "GET / HTTP/2.0\r\n\r\n",
                             "GET / HTTP/1.10\r\n\r\n",
                             "GET / HTTP/1.1 \r\n\r\n",
                             "GET / HTTP/1.1\r\n folded: value\r\n\r\n",
                             "GET / HTTP/1.1\r\nX : value\r\n\r\n",
                             "GET / HTTP/1.1\r\n: value\r\n\r\n",
                             "GET / HTTP/1.1\r\nX\x01: value\r\n\r\n",
                             "GET / HTTP/1.1\r\nX: value\x7f\r\n\r\n",
                             "GET / HTTP/1.1\r\nX: value\r\n\tcontinued\r\n\r\n",
                             "GET /\x80 HTTP/1.1\r\n\r\n"};
    lh_http_parser_t parser;
    lh_http_parser_init(&parser);
    for (unsigned i = 0; i < sizeof invalid / sizeof invalid[0]; ++i)
    {
        lh_test_at_text(test, invalid[i]);
        lh_http_request_t request;
        lh_http_header_t headers[4];
        lh_test_check_eq(test,
                         lh_http_parser_request(&parser, view(invalid[i], strlen(invalid[i])),
                                                &request, headers, 4),
                         lh_http_parse_error);
        lh_test_check_ne(test, lh_http_parser_get_error(&parser), lh_http_error_none);
        lh_test_check_eq(test, lh_http_parser_get_consumed(&parser), 0);
        lh_test_check_le(test, lh_http_parser_get_error_offset(&parser), strlen(invalid[i]));
    }
    const char nul[] = "GET / HTTP/1.1\r\nX: a\0b\r\n\r\n";
    lh_http_request_t request;
    lh_http_header_t headers[4];
    lh_test_check_eq(
        test, lh_http_parser_request(&parser, view(nul, sizeof nul - 1), &request, headers, 4),
        lh_http_parse_error);
}

lh_void
http_parser_enforces_limits_and_argument_contracts(lh_test_t *test)
{
    const char *empty = "GET / HTTP/1.1\r\n\r\n";
    const char *field = "GET / HTTP/1.1\r\nX: a\r\n\r\n";
    lh_http_parser_t parser;
    lh_http_parser_init(&parser);
    lh_http_request_t request;
    lh_test_require_eq(
        test, lh_http_parser_request(&parser, view(empty, strlen(empty)), &request, lh_null, 0),
        lh_http_parse_complete);
    lh_test_check_eq(
        test, lh_http_parser_request(&parser, view(field, strlen(field)), &request, lh_null, 0),
        lh_http_parse_error);
    lh_test_check_eq(test, lh_http_parser_get_error(&parser), lh_http_error_header_capacity);
    lh_test_check_eq(
        test, lh_http_parser_request(&parser, view(field, strlen(field)), &request, lh_null, 1),
        lh_http_parse_error);
    lh_test_check_eq(test, lh_http_parser_get_error(&parser), lh_http_error_argument);
    lh_http_header_t header;
    lh_test_check_eq(test, lh_http_parser_request(&parser, view(lh_null, 1), &request, &header, 1),
                     lh_http_parse_error);
    lh_test_check_eq(test, lh_http_parser_request(&parser, view(lh_null, 0), &request, &header, 1),
                     lh_http_parse_incomplete);
    lh_test_check_eq(
        test, lh_http_parser_request(lh_null, view(empty, strlen(empty)), &request, &header, 1),
        lh_http_parse_error);
    lh_test_check_eq(
        test, lh_http_parser_request(&parser, view(empty, strlen(empty)), lh_null, &header, 1),
        lh_http_parse_error);
    lh_http_parser_set_limits(&parser, strlen(empty), 14);
    lh_test_require_eq(
        test, lh_http_parser_request(&parser, view(empty, strlen(empty)), &request, &header, 1),
        lh_http_parse_complete);
    lh_http_parser_set_limits(&parser, strlen(empty) - 1, 14);
    lh_test_check_eq(
        test, lh_http_parser_request(&parser, view(empty, strlen(empty)), &request, &header, 1),
        lh_http_parse_error);
    lh_test_check_eq(test, lh_http_parser_get_error(&parser), lh_http_error_head_size);
    lh_http_parser_set_limits(&parser, 8192, 13);
    lh_test_check_eq(
        test, lh_http_parser_request(&parser, view(empty, strlen(empty)), &request, &header, 1),
        lh_http_parse_error);
    lh_test_check_eq(test, lh_http_parser_get_error(&parser), lh_http_error_line_size);
    lh_http_parser_set_limits(&parser, 0, 14);
    lh_test_check_eq(
        test, lh_http_parser_request(&parser, view(empty, strlen(empty)), &request, &header, 1),
        lh_http_parse_error);
    lh_test_check_eq(test, lh_http_parser_get_error(&parser), lh_http_error_argument);
}

lh_void
http_parser_parses_responses_and_rejects_invalid_status_lines(lh_test_t *test)
{
    const char *text = "HTTP/1.1 200 OK\r\nContent-Length: 4\r\n\r\n";
    lh_http_parser_t parser;
    lh_http_parser_init(&parser);
    lh_http_response_t response;
    lh_http_header_t headers[2];
    for (lh_usize_t size = 0; size < strlen(text); ++size)
    {
        lh_test_check_eq(test,
                         lh_http_parser_response(&parser, view(text, size), &response, headers, 2),
                         lh_http_parse_incomplete);
    }
    lh_test_require_eq(
        test, lh_http_parser_response(&parser, view(text, strlen(text)), &response, headers, 2),
        lh_http_parse_complete);
    lh_test_check(test, response.status == 200 && response.version_minor == 1 &&
                            response.header_count == 1);
    check_view(test, response.reason, "OK");
    check_view(test, headers[0].name, "Content-Length");
    const char *bad[] = {"HTTP/1.1 099 Bad\r\n\r\n", "HTTP/1.1 600 Bad\r\n\r\n",
                         "HTTP/1.1 20 OK\r\n\r\n", "HTTP/1.1 200\r\n\r\n",
                         "HTTP/1.1 200 Bad\x01\r\n\r\n"};
    for (unsigned i = 0; i < sizeof bad / sizeof bad[0]; ++i)
    {
        lh_test_check_eq(
            test,
            lh_http_parser_response(&parser, view(bad[i], strlen(bad[i])), &response, headers, 2),
            lh_http_parse_error);
    }
    text = "HTTP/1.0 204 \r\n\r\n";
    lh_test_require_eq(
        test, lh_http_parser_response(&parser, view(text, strlen(text)), &response, headers, 2),
        lh_http_parse_complete);
    lh_test_check_eq(test, response.reason.size, 0);
}

lh_void
http_parser_arbitrary_bytes_preserve_bounds(lh_test_t *test)
{
    lh_u32_t seed = 0x594ea13U;

    struct guarded
    {
        lh_u32_t before;
        lh_http_header_t headers[2];
        lh_u32_t after;
    } guarded;

    lh_http_parser_t parser;
    lh_http_parser_init(&parser);
    lh_http_parser_set_limits(&parser, 256, 128);
    for (unsigned iteration = 0; iteration < 10000; ++iteration)
    {
        lh_test_at(test, iteration);
        char input[512];
        unsigned size = iteration % sizeof input;
        for (unsigned i = 0; i < size; ++i)
        {
            seed = seed * 1664525U + 1013904223U;
            input[i] = (char)(seed >> 24);
        }
        guarded.before = guarded.after = 0x12345678U;
        lh_http_request_t request;
        lh_http_parse_status_t result =
            lh_http_parser_request(&parser, view(input, size), &request, guarded.headers, 2);
        lh_test_check_le(test, result, lh_http_parse_error);
        lh_test_check_le(test, parser.consumed, size);
        lh_test_check(test, guarded.before == 0x12345678U && guarded.after == 0x12345678U);
        lh_http_response_t response;
        result = lh_http_parser_response(&parser, view(input, size), &response, guarded.headers, 2);
        lh_test_check_le(test, result, lh_http_parse_error);
        lh_test_check_le(test, parser.consumed, size);
        lh_test_check(test, guarded.before == 0x12345678U && guarded.after == 0x12345678U);
    }
}

/* -- Steps -------------------------------------------------------------------- */

lh_void
http_parser_fail_records_and_reports_an_error(lh_test_t *test)
{
    lh_http_parser_t parser;
    lh_http_parser_init(&parser);
    lh_test_check_eq(test, lh_http_parser_fail(&parser, lh_http_error_header, 12),
                     lh_http_parse_error);
    lh_test_check_eq(test, lh_http_parser_get_error(&parser), lh_http_error_header);
    lh_test_check_eq(test, lh_http_parser_get_error_offset(&parser), 12u);
}

lh_void
http_parser_begin_clears_diagnostics_and_checks_arguments(lh_test_t *test)
{
    lh_http_parser_t parser;
    lh_http_parser_init(&parser);
    lh_http_parser_fail(&parser, lh_http_error_header, 3);
    lh_http_request_t request;
    lh_test_check(test, lh_http_parser_begin(&parser, view("", 0), &request, lh_null, 0));
    lh_test_check_eq(test, lh_http_parser_get_error(&parser), lh_http_error_none);
    lh_test_check(test, !lh_http_parser_begin(&parser, view("", 0), lh_null, lh_null, 0));
    lh_test_check_eq(test, lh_http_parser_get_error(&parser), lh_http_error_argument);
    lh_test_check(test, !lh_http_parser_begin(&parser, view("", 0), &request, lh_null, 2));
    lh_test_check(test, !lh_http_parser_begin(lh_null, view("", 0), &request, lh_null, 0));
}

lh_void
http_parser_find_line_finds_crlf_and_rejects_bare_endings(lh_test_t *test)
{
    lh_http_parser_t parser;
    lh_http_parser_init(&parser);
    lh_usize_t end = 0;
    lh_test_check_eq(test, lh_http_parser_find_line(&parser, view("ab\r\ncd", 6), 0, &end),
                     lh_http_parse_complete);
    lh_test_check_eq(test, end, 2u);
    lh_test_check_eq(test, lh_http_parser_find_line(&parser, view("ab\r", 3), 0, &end),
                     lh_http_parse_incomplete);
    lh_test_check_eq(test, lh_http_parser_find_line(&parser, view("ab\ncd", 5), 0, &end),
                     lh_http_parse_error);
    lh_test_check_eq(test, lh_http_parser_get_error(&parser), lh_http_error_line_ending);
    lh_test_check_eq(test, lh_http_parser_get_error_offset(&parser), 2u);
}

lh_void
http_parser_parse_field_splits_name_and_trims_the_value(lh_test_t *test)
{
    lh_http_parser_t parser;
    lh_http_parser_init(&parser);
    const char line[] = "X-Name: \t value \t";
    lh_http_header_t header;
    lh_test_require_eq(test,
                       lh_http_parser_parse_field(&parser, view(line, sizeof line - 1), 0,
                                                  sizeof line - 1, &header),
                       lh_http_parse_complete);
    check_view(test, header.name, "X-Name");
    check_view(test, header.value, "value");
    lh_test_check_eq(test,
                     lh_http_parser_parse_field(&parser, view("Bad Name: v", 11), 0, 11, &header),
                     lh_http_parse_error);
    lh_test_check_eq(test, lh_http_parser_get_error_offset(&parser), 3u);
}

lh_void
http_parser_parse_status_line_reads_code_and_reason(lh_test_t *test)
{
    lh_http_parser_t parser;
    lh_http_parser_init(&parser);
    const char line[] = "HTTP/1.1 404 Not Found";
    lh_http_response_t response;
    lh_test_require_eq(test,
                       lh_http_parser_parse_status_line(&parser, view(line, sizeof line - 1),
                                                        sizeof line - 1, &response),
                       lh_http_parse_complete);
    lh_test_check_eq(test, response.status, 404);
    lh_test_check_eq(test, response.version_minor, 1);
    check_view(test, response.reason, "Not Found");
    lh_test_check_eq(
        test, lh_http_parser_parse_status_line(&parser, view("HTTP/1.1 600 X", 14), 14, &response),
        lh_http_parse_error);
}

/* -- Accessors ---------------------------------------------------------------- */

lh_void
http_request_accessors_store_and_return_each_field(lh_test_t *test)
{
    lh_http_request_t request;
    lh_http_request_set_method(&request, view("GET", 3));
    lh_http_request_set_target(&request, view("/a", 2));
    lh_http_request_set_version_minor(&request, 1);
    lh_http_request_set_header_count(&request, 4);
    check_view(test, *lh_http_request_get_method(&request), "GET");
    check_view(test, *lh_http_request_get_target(&request), "/a");
    lh_test_check_eq(test, lh_http_request_get_version_minor(&request), 1);
    lh_test_check_eq(test, lh_http_request_get_header_count(&request), 4u);
}

lh_void
http_response_accessors_store_and_return_each_field(lh_test_t *test)
{
    lh_http_response_t response;
    lh_http_response_set_reason(&response, view("OK", 2));
    lh_http_response_set_status(&response, 200);
    lh_http_response_set_version_minor(&response, 0);
    lh_http_response_set_header_count(&response, 2);
    check_view(test, *lh_http_response_get_reason(&response), "OK");
    lh_test_check_eq(test, lh_http_response_get_status(&response), 200);
    lh_test_check_eq(test, lh_http_response_get_version_minor(&response), 0);
    lh_test_check_eq(test, lh_http_response_get_header_count(&response), 2u);
}

lh_void
http_header_accessors_store_and_return_name_and_value(lh_test_t *test)
{
    lh_http_header_t header;
    lh_http_header_set_name(&header, view("Host", 4));
    lh_http_header_set_value(&header, view("x", 1));
    check_view(test, *lh_http_header_get_name(&header), "Host");
    check_view(test, *lh_http_header_get_value(&header), "x");
}

lh_void
http_parser_accessors_store_limits_and_diagnostics(lh_test_t *test)
{
    lh_http_parser_t parser;
    lh_http_parser_init(&parser);
    lh_test_check_eq(test, lh_http_parser_get_head_size_max(&parser), 8192u);
    lh_test_check_eq(test, lh_http_parser_get_line_size_max(&parser), 4096u);
    lh_http_parser_set_consumed(&parser, 9);
    lh_test_check_eq(test, lh_http_parser_get_consumed(&parser), 9u);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(http_header_find, matches_case_insensitively_and_returns_first),
    lh_test_entry_of(http_parser, prefixes_complete_only_after_the_full_head),
    lh_test_entry_of(http_parser, rejects_invalid_request_syntax),
    lh_test_entry_of(http_parser, enforces_limits_and_argument_contracts),
    lh_test_entry_of(http_parser, parses_responses_and_rejects_invalid_status_lines),
    lh_test_entry_of(http_parser, arbitrary_bytes_preserve_bounds),
    lh_test_entry_of(http_parser_fail, records_and_reports_an_error),
    lh_test_entry_of(http_parser_begin, clears_diagnostics_and_checks_arguments),
    lh_test_entry_of(http_parser_find_line, finds_crlf_and_rejects_bare_endings),
    lh_test_entry_of(http_parser_parse_field, splits_name_and_trims_the_value),
    lh_test_entry_of(http_parser_parse_status_line, reads_code_and_reason),
    lh_test_entry_of(http_request_accessors, store_and_return_each_field),
    lh_test_entry_of(http_response_accessors, store_and_return_each_field),
    lh_test_entry_of(http_header_accessors, store_and_return_name_and_value),
    lh_test_entry_of(http_parser_accessors, store_limits_and_diagnostics),
};

const lh_test_list_t lh_core_http_parser_tests = lh_test_list_initializer(entries);
