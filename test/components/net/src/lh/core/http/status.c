/**
 * @file status.c
 * @brief HTTP status code and reason tests.
 */

#include <lh/core/http/status.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
http_status_is_valid_accepts_the_http_status_range(lh_test_t *test)
{
    lh_test_check(test, !lh_http_status_is_valid(99));
    lh_test_check(test, lh_http_status_is_valid(100));
    lh_test_check(test, lh_http_status_is_valid(599));
    lh_test_check(test, !lh_http_status_is_valid(600));
}

lh_void
http_status_get_reason_returns_known_phrases_and_empty_for_unknown_codes(lh_test_t *test)
{
    const lh_str_view_t ok = lh_http_status_get_reason(lh_http_status_ok);
    const lh_str_view_t error = lh_http_status_get_reason(lh_http_status_internal_server_error);
    const lh_str_view_t unknown = lh_http_status_get_reason(418);
    lh_test_check_chars_eq(test, lh_str_view_get_data(lh_addr_of(ok)),
                           lh_str_view_get_size(lh_addr_of(ok)), "OK");
    lh_test_check_chars_eq(test, lh_str_view_get_data(lh_addr_of(error)),
                           lh_str_view_get_size(lh_addr_of(error)), "Internal Server Error");
    lh_test_check(test, lh_str_view_is_empty(lh_addr_of(unknown)));
}

lh_void
http_status_is_content_forbidden_covers_status_only_restrictions(lh_test_t *test)
{
    lh_test_check(test, !lh_http_status_is_content_forbidden(99));
    lh_test_check(test, lh_http_status_is_content_forbidden(100));
    lh_test_check(test, lh_http_status_is_content_forbidden(199));
    lh_test_check(test, !lh_http_status_is_content_forbidden(lh_http_status_ok));
    lh_test_check(test, lh_http_status_is_content_forbidden(lh_http_status_no_content));
    lh_test_check(test, lh_http_status_is_content_forbidden(lh_http_status_reset_content));
    lh_test_check(test, lh_http_status_is_content_forbidden(lh_http_status_not_modified));
    lh_test_check(test, !lh_http_status_is_content_forbidden(lh_http_status_not_found));
}

lh_void
http_status_is_success_accepts_only_the_2xx_class(lh_test_t *test)
{
    lh_test_check(test, !lh_http_status_is_success(199));
    lh_test_check(test, lh_http_status_is_success(200));
    lh_test_check(test, lh_http_status_is_success(299));
    lh_test_check(test, !lh_http_status_is_success(300));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(http_status_is_valid, accepts_the_http_status_range),
    lh_test_entry_of(http_status_get_reason, returns_known_phrases_and_empty_for_unknown_codes),
    lh_test_entry_of(http_status_is_content_forbidden, covers_status_only_restrictions),
    lh_test_entry_of(http_status_is_success, accepts_only_the_2xx_class),
};

const lh_test_list_t lh_core_http_status_tests = lh_test_list_initializer(entries);
