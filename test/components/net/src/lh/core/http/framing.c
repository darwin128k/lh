/**
 * @file framing.c
 * @brief HTTP request body framing tests.
 */

#include <lh/core/http/framing.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_void
http_framing_accepts_one_decimal_length_and_missing_length(lh_test_t *test)
{
    lh_usize_t length = 9;
    lh_test_check(test, lh_http_framing_try_get_content_length(lh_null, 0, lh_addr_of(length)));
    lh_test_check_eq(test, length, 0u);
    lh_http_header_t field;
    lh_http_header_set(lh_addr_of(field), lh_str_view_lit("content-length"),
                       lh_str_view_lit("0042"));
    lh_test_check_eq(test, lh_http_framing_get_content_length(lh_addr_of(field), 1), 42u);
}

lh_void
http_framing_rejects_ambiguous_unsupported_and_invalid_lengths(lh_test_t *test)
{
    const lh_str_view_t name = lh_str_view_lit("Content-Length");
    lh_http_header_t fields[2];
    lh_http_header_set(lh_addr_of(fields[0]), name, lh_str_view_lit("1"));
    lh_http_header_set(lh_addr_of(fields[1]), name, lh_str_view_lit("1"));
    lh_usize_t length = 17;
    lh_test_check(test, !lh_http_framing_try_get_content_length(fields, 2, lh_addr_of(length)));
    lh_test_check_eq(test, length, 17u);
    lh_test_check_death(test, lh_http_framing_get_content_length(fields, 2));
    lh_http_header_set(lh_addr_of(fields[1]), lh_str_view_lit("Transfer-Encoding"),
                       lh_str_view_lit("chunked"));
    lh_test_check(test, !lh_http_framing_try_get_content_length(fields, 2, lh_addr_of(length)));
    lh_http_header_set(lh_addr_of(fields[0]), name, lh_str_view_lit("1, 1"));
    lh_test_check(test, !lh_http_framing_try_get_content_length(fields, 1, lh_addr_of(length)));
    lh_http_header_set(lh_addr_of(fields[0]), name,
                       lh_str_view_lit("999999999999999999999999999999999999"));
    lh_test_check(test, !lh_http_framing_try_get_content_length(fields, 1, lh_addr_of(length)));
    lh_test_check_eq(test, length, 17u);
}

lh_void
http_framing_is_chunked_checks_coding_and_ambiguous_lengths(lh_test_t *test)
{
    lh_bool_t chunked = lh_bool_true;
    lh_test_check(test, lh_http_framing_try_is_chunked(lh_null, 0U, &chunked));
    lh_test_check(test, !chunked);
    lh_http_header_t fields[2];
    lh_http_header_set(&fields[0], lh_str_view_lit("Transfer-Encoding"),
                       lh_str_view_lit("ChUnKeD"));
    lh_test_check(test, lh_http_framing_is_chunked(fields, 1U));
    lh_http_header_set(&fields[1], lh_str_view_lit("Content-Length"), lh_str_view_lit("0"));
    chunked = lh_bool_false;
    lh_test_check(test, !lh_http_framing_try_is_chunked(fields, 2U, &chunked));
    lh_test_check(test, !chunked);
    lh_test_check_death(test, lh_http_framing_is_chunked(fields, 2U));
    lh_http_header_set(&fields[1], lh_str_view_lit("Transfer-Encoding"),
                       lh_str_view_lit("chunked"));
    lh_test_check(test, !lh_http_framing_try_is_chunked(fields, 2U, &chunked));
    lh_http_header_set(&fields[0], lh_str_view_lit("Transfer-Encoding"),
                       lh_str_view_lit("gzip, chunked"));
    lh_test_check(test, lh_http_framing_try_is_chunked(fields, 1U, &chunked));
    lh_test_check(test, chunked);
}

lh_void
http_framing_get_transfer_validates_gzip_chunked_and_rejects_ambiguous_chains(lh_test_t *test)
{
    lh_bool_t chunked = lh_bool_false;
    lh_bool_t gzip = lh_bool_false;
    lh_test_check(test, lh_http_framing_try_get_transfer(lh_null, 0U, &chunked, &gzip));
    lh_test_check(test, !chunked);
    lh_test_check(test, !gzip);
    lh_http_header_t fields[2];
    lh_http_header_set(&fields[0], lh_str_view_lit("Transfer-Encoding"),
                       lh_str_view_lit(" GzIp , ChUnKeD "));
    lh_http_framing_get_transfer(fields, 1U, &chunked, &gzip);
    lh_test_check(test, chunked);
    lh_test_check(test, gzip);
    const char *values[] = {"gzip", "chunked, gzip", "gzip, chunked,", "gzip,,chunked",
                            "gzip, gzip, chunked"};
    for (lh_usize_t i_value = 0; i_value < sizeof(values) / sizeof(values[0]); ++i_value)
    {
        const char *value = values[i_value];

        lh_str_view_t view;
        lh_str_view_init(&view, value);
        lh_http_header_set(&fields[0], lh_str_view_lit("Transfer-Encoding"), view);
        chunked = lh_bool_true;
        gzip = lh_bool_false;
        lh_test_at(test, value);
        lh_test_check(test, !lh_http_framing_try_get_transfer(fields, 1U, &chunked, &gzip));
        lh_test_check(test, chunked);
        lh_test_check(test, !gzip);
    }
    lh_http_header_set(&fields[0], lh_str_view_lit("Transfer-Encoding"),
                       lh_str_view_lit("gzip, chunked"));
    lh_http_header_set(&fields[1], lh_str_view_lit("Content-Length"), lh_str_view_lit("4"));
    lh_test_check(test, !lh_http_framing_try_get_transfer(fields, 2U, &chunked, &gzip));
    lh_test_check_death(test, lh_http_framing_get_transfer(fields, 2U, &chunked, &gzip));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(http_framing, accepts_one_decimal_length_and_missing_length),
    lh_test_entry_of(http_framing, rejects_ambiguous_unsupported_and_invalid_lengths),
    lh_test_entry_of(http_framing_is_chunked, checks_coding_and_ambiguous_lengths),
    lh_test_entry_of(http_framing_get_transfer,
                     validates_gzip_chunked_and_rejects_ambiguous_chains),
};

const lh_test_list_t lh_core_http_framing_tests = lh_test_list_initializer(entries);
