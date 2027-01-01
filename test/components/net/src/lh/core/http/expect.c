/**
 * @file expect.c
 * @brief HTTP request expectation parsing tests.
 */

#include <lh/core/http/expect.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_void
http_expect_get_continue_accepts_absence_and_case_insensitive_lists(lh_test_t *test)
{
    lh_test_check(test, !lh_http_expect_get_continue(lh_null, 0U));
    lh_http_header_t headers[2];
    lh_http_header_set(&headers[0], lh_str_view_lit("Expect"),
                       lh_str_view_lit(" 100-Continue, 100-continue "));
    lh_http_header_set(&headers[1], lh_str_view_lit("expect"), lh_str_view_lit("100-continue"));
    lh_test_check(test, lh_http_expect_get_continue(headers, 2U));
}

lh_void
http_expect_try_get_continue_rejects_unsupported_members_without_changing_output(lh_test_t *test)
{
    lh_http_header_t field;
    lh_http_header_set(&field, lh_str_view_lit("Expect"),
                       lh_str_view_lit("100-continue, surprise"));
    lh_bool_t value = lh_bool_true;
    lh_test_check(test, !lh_http_expect_try_get_continue(&field, 1U, &value));
    lh_test_check(test, value);
    lh_test_check_death(test, lh_http_expect_get_continue(&field, 1U));
    lh_http_header_set(&field, lh_str_view_lit("Expect"), lh_str_view_lit(" , "));
    lh_test_check(test, !lh_http_expect_try_get_continue(&field, 1U, &value));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(http_expect_get_continue, accepts_absence_and_case_insensitive_lists),
    lh_test_entry_of(http_expect_try_get_continue,
                     rejects_unsupported_members_without_changing_output),
};

const lh_test_list_t lh_core_http_expect_tests = lh_test_list_initializer(entries);
