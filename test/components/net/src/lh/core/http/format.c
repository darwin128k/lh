/**
 * @file format.c
 * @brief HTTP response and field serialization tests.
 */

#include <lh/core/http/format.h>
#include <lh/core/http/parser.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_void
http_header_set_stores_borrowed_name_and_value(lh_test_t *test)
{
    const lh_str_view_t name = lh_str_view_initializer_lit("Content-Type");
    const lh_str_view_t value = lh_str_view_initializer_lit("text/plain");
    lh_http_header_t header;
    lh_http_header_set(lh_addr_of(header), name, value);
    lh_test_check(test, lh_str_view_equals(lh_http_header_get_name(lh_addr_of(header)),
                                           lh_addr_of(name), lh_bool_false));
    lh_test_check(test, lh_str_view_equals(lh_http_header_get_value(lh_addr_of(header)),
                                           lh_addr_of(value), lh_bool_false));
}

lh_void
http_format_status_line_writes_a_valid_line_and_rejects_invalid_status(lh_test_t *test)
{
    lh_http_response_t response;
    lh_http_response_set_status(lh_addr_of(response), 200);
    lh_http_response_set_version_minor(lh_addr_of(response), 1);
    const lh_str_view_t reason = lh_str_view_initializer_lit("OK");
    lh_http_response_set_reason(lh_addr_of(response), reason);
    lh_usize_t offset = 0;
    char out[64];
    lh_test_require(test, lh_http_format_try_status_line(lh_addr_of(response), out, sizeof(out),
                                                         lh_addr_of(offset)));
    lh_test_check_chars_eq(test, out, offset, "HTTP/1.1 200 OK\r\n");
    lh_http_response_set_status(lh_addr_of(response), 99);
    offset = 0;
    lh_test_check(test, !lh_http_format_try_status_line(lh_addr_of(response), out, sizeof(out),
                                                        lh_addr_of(offset)));
    lh_test_check_eq(test, offset, 0u);
    lh_test_check_death(test, lh_http_format_status_line(lh_addr_of(response), out, sizeof(out),
                                                         lh_addr_of(offset)));
    lh_http_response_set_status(lh_addr_of(response), 200);
    lh_http_response_set_version_minor(lh_addr_of(response), 10);
    lh_test_check(test, !lh_http_format_try_status_line(lh_addr_of(response), out, sizeof(out),
                                                        lh_addr_of(offset)));
}

lh_void
http_format_header_writes_fields_and_rejects_insufficient_space(lh_test_t *test)
{
    const lh_str_view_t name = lh_str_view_initializer_lit("X-Test");
    const lh_str_view_t value = lh_str_view_initializer_lit("hello");
    lh_http_header_t header;
    lh_http_header_set(lh_addr_of(header), name, value);
    lh_usize_t offset = 0;
    char out[32];
    lh_test_require(
        test, lh_http_format_try_header(lh_addr_of(header), out, sizeof(out), lh_addr_of(offset)));
    lh_test_check_chars_eq(test, out, offset, "X-Test: hello\r\n");
    offset = 0;
    lh_test_check(test, !lh_http_format_try_header(lh_addr_of(header), out, 1, lh_addr_of(offset)));
    offset = 0;
    lh_test_check_death(test,
                        lh_http_format_header(lh_addr_of(header), out, 1, lh_addr_of(offset)));
}

lh_void
http_format_response_head_roundtrips_status_and_fields(lh_test_t *test)
{
    lh_http_response_t response;
    lh_http_response_set_status(lh_addr_of(response), 101);
    lh_http_response_set_version_minor(lh_addr_of(response), 1);
    const lh_str_view_t reason = lh_str_view_initializer_lit("Switching Protocols");
    lh_http_response_set_reason(lh_addr_of(response), reason);
    lh_http_response_set_header_count(lh_addr_of(response), 2);
    const lh_str_view_t name1 = lh_str_view_initializer_lit("Upgrade");
    const lh_str_view_t value1 = lh_str_view_initializer_lit("websocket");
    const lh_str_view_t name2 = lh_str_view_initializer_lit("X-Empty");
    const lh_str_view_t value2 = lh_str_view_initializer_lit("");
    lh_http_header_t fields[2];
    lh_http_header_set(lh_addr_of(fields[0]), name1, value1);
    lh_http_header_set(lh_addr_of(fields[1]), name2, value2);
    lh_usize_t offset = 0;
    char out[128];
    lh_test_require(test, lh_http_format_try_response_head(lh_addr_of(response), fields, out,
                                                           sizeof(out), lh_addr_of(offset)));
    lh_test_check_chars_eq(
        test, out, offset,
        "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nX-Empty: \r\n\r\n");
    lh_http_parser_t parser;
    lh_http_parser_init(lh_addr_of(parser));
    const lh_str_view_t input = lh_str_view_initializer(out, offset);
    lh_http_response_t parsed;
    lh_http_header_t parsed_fields[2];
    lh_test_require_eq(
        test,
        lh_http_parser_response(lh_addr_of(parser), input, lh_addr_of(parsed), parsed_fields, 2),
        lh_http_parse_complete);
    lh_test_check_eq(test, lh_http_response_get_status(lh_addr_of(parsed)), 101u);
    lh_test_check_eq(test, lh_http_response_get_header_count(lh_addr_of(parsed)), 2u);
    lh_test_check(test, lh_str_view_equals(lh_http_header_get_value(lh_addr_of(parsed_fields[0])),
                                           lh_addr_of(value1), lh_bool_false));
    offset = 0;
    lh_test_check(test, !lh_http_format_try_response_head(lh_addr_of(response), fields, out, 4,
                                                          lh_addr_of(offset)));
    offset = 0;
    lh_test_check_death(test, lh_http_format_response_head(lh_addr_of(response), fields, out, 4,
                                                           lh_addr_of(offset)));
}

lh_void
http_format_response_head_supports_empty_reason_no_fields_and_prefix(lh_test_t *test)
{
    lh_http_response_t response;
    lh_http_response_set_status(lh_addr_of(response), 418);
    lh_http_response_set_version_minor(lh_addr_of(response), 0);
    lh_http_response_set_reason(lh_addr_of(response), lh_str_view_empty());
    lh_http_response_set_header_count(lh_addr_of(response), 0);
    char out[32] = {'x', 'y'};
    lh_usize_t offset = 2;

    lh_test_require(test, lh_http_format_try_response_head(lh_addr_of(response), lh_null, out,
                                                           sizeof(out), lh_addr_of(offset)));
    lh_test_check_chars_eq(test, out, offset, "xyHTTP/1.0 418 \r\n\r\n");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(http_header_set, stores_borrowed_name_and_value),
    lh_test_entry_of(http_format_status_line, writes_a_valid_line_and_rejects_invalid_status),
    lh_test_entry_of(http_format_header, writes_fields_and_rejects_insufficient_space),
    lh_test_entry_of(http_format_response_head, roundtrips_status_and_fields),
    lh_test_entry_of(http_format_response_head, supports_empty_reason_no_fields_and_prefix),
};

const lh_test_list_t lh_core_http_format_tests = lh_test_list_initializer(entries);
