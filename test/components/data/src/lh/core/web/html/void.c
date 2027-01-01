/**
 * @file void.c
 * @brief Which HTML elements are void.
 */

#include <lh/core/web/html/void.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
web_html_void_knows_the_void_elements_in_any_case(lh_test_t *test)
{
    lh_test_check(test, lh_web_html_void_is_name(lh_str_view_lit("br")));
    lh_test_check(test, lh_web_html_void_is_name(lh_str_view_lit("meta")));
    lh_test_check(test, lh_web_html_void_is_name(lh_str_view_lit("IMG")));
    lh_test_check(test, lh_web_html_void_is_name(lh_str_view_lit("wbr")));
}

lh_void
web_html_void_everything_else_has_content(lh_test_t *test)
{
    lh_test_check(test, !lh_web_html_void_is_name(lh_str_view_lit("p")));
    lh_test_check(test, !lh_web_html_void_is_name(lh_str_view_lit("canvas")));
    lh_test_check(test, !lh_web_html_void_is_name(lh_str_view_lit("brr")));
    lh_test_check(test, !lh_web_html_void_is_name(lh_str_view_lit("b")));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(web_html_void, knows_the_void_elements_in_any_case),
    lh_test_entry_of(web_html_void, everything_else_has_content),
};

const lh_test_list_t lh_core_web_html_void_tests = lh_test_list_initializer(entries);
