/**
 * @file encoding.c
 * @brief Tests for HTTP request content coding selection.
 */

#include <lh/core/http/content/encoding.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_void
http_content_encoding_accepts_gzip_identity_and_absence(lh_test_t *test)
{
    lh_bool_t gzip = lh_bool_true;
    lh_test_check(test, lh_http_content_encoding_try_is_gzip(lh_null, 0U, &gzip));
    lh_test_check(test, !gzip);
    lh_http_header_t field;
    lh_http_header_set(&field, lh_str_view_lit("content-encoding"), lh_str_view_lit("GZip"));
    lh_test_check(test, lh_http_content_encoding_is_gzip(&field, 1U));
    lh_http_header_set(&field, lh_str_view_lit("Content-Encoding"), lh_str_view_lit("identity"));
    lh_test_check(test, !lh_http_content_encoding_is_gzip(&field, 1U));
}

lh_void
http_content_encoding_rejects_unknown_lists_and_repeated_fields(lh_test_t *test)
{
    lh_http_header_t fields[2];
    lh_http_header_set(&fields[0], lh_str_view_lit("Content-Encoding"),
                       lh_str_view_lit("gzip, gzip"));
    lh_bool_t gzip = lh_bool_true;
    lh_test_check(test, !lh_http_content_encoding_try_is_gzip(fields, 1U, &gzip));
    lh_test_check(test, gzip);
    lh_test_check_death(test, lh_http_content_encoding_is_gzip(fields, 1U));
    lh_http_header_set(&fields[0], lh_str_view_lit("Content-Encoding"), lh_str_view_lit("br"));
    lh_test_check(test, !lh_http_content_encoding_try_is_gzip(fields, 1U, &gzip));
    lh_http_header_set(&fields[0], lh_str_view_lit("Content-Encoding"), lh_str_view_lit("gzip"));
    lh_http_header_set(&fields[1], lh_str_view_lit("content-encoding"), lh_str_view_lit("gzip"));
    lh_test_check(test, !lh_http_content_encoding_try_is_gzip(fields, 2U, &gzip));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(http_content_encoding, accepts_gzip_identity_and_absence),
    lh_test_entry_of(http_content_encoding, rejects_unknown_lists_and_repeated_fields),
};

const lh_test_list_t lh_core_http_content_encoding_tests = lh_test_list_initializer(entries);
