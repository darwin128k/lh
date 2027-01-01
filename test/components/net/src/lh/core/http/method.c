/**
 * @file method.c
 * @brief Known HTTP method names and request matching.
 */

#include <lh/core/http/method.h>
#include <lh/core/http/request.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_void
http_method_get_name_returns_known_wire_tokens(lh_test_t *test)
{
    const lh_http_method_kind_t methods[] = {
        lh_http_method_get,     lh_http_method_head,   lh_http_method_post,
        lh_http_method_put,     lh_http_method_delete, lh_http_method_connect,
        lh_http_method_options, lh_http_method_trace,  lh_http_method_patch};
    const char *names[] = {"GET",     "HEAD",    "POST",  "PUT",  "DELETE",
                           "CONNECT", "OPTIONS", "TRACE", "PATCH"};
    for (lh_usize_t i = 0; i < 9; i = lh_math_add_one(i))
    {
        const lh_str_view_t name = lh_http_method_get_name(methods[i]);
        lh_test_check_string_eq(test,
                                lh_test_string_from_bytes(lh_str_view_get_data(lh_addr_of(name)),
                                                          lh_str_view_get_size(lh_addr_of(name))),
                                names[i]);
    }
    const lh_str_view_t unknown = lh_http_method_get_name((lh_http_method_kind_t)99);
    lh_test_check(test, lh_str_view_is_empty(lh_addr_of(unknown)));
}

lh_void
http_request_is_method_compares_case_sensitively_and_rejects_unknown_kinds(lh_test_t *test)
{
    const lh_str_view_t upper = lh_str_view_initializer_lit("HEAD");
    const lh_str_view_t lower = lh_str_view_initializer_lit("head");
    lh_http_request_t request;
    lh_http_request_set_method(lh_addr_of(request), upper);
    lh_test_check(test, lh_http_request_is_method(lh_addr_of(request), lh_http_method_head));
    lh_test_check(test, !lh_http_request_is_method(lh_addr_of(request), lh_http_method_get));
    lh_test_check(test, !lh_http_request_is_method(lh_addr_of(request), (lh_http_method_kind_t)99));
    lh_http_request_set_method(lh_addr_of(request), lower);
    lh_test_check(test, !lh_http_request_is_method(lh_addr_of(request), lh_http_method_head));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(http_method_get_name, returns_known_wire_tokens),
    lh_test_entry_of(http_request_is_method, compares_case_sensitively_and_rejects_unknown_kinds),
};

const lh_test_list_t lh_core_http_method_tests = lh_test_list_initializer(entries);
