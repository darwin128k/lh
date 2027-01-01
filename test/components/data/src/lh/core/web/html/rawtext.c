/**
 * @file rawtext.c
 * @brief Which HTML elements hold raw text.
 */

#include <lh/core/web/html/rawtext.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
web_html_rawtext_script_and_style_in_any_case(lh_test_t *test)
{
    lh_test_check(test, lh_web_html_rawtext_is_name(lh_str_view_lit("script")));
    lh_test_check(test, lh_web_html_rawtext_is_name(lh_str_view_lit("STYLE")));
    lh_test_check(test, !lh_web_html_rawtext_is_name(lh_str_view_lit("title")));
    lh_test_check(test, !lh_web_html_rawtext_is_name(lh_str_view_lit("scripts")));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(web_html_rawtext, script_and_style_in_any_case),
};

const lh_test_list_t lh_core_web_html_rawtext_tests = lh_test_list_initializer(entries);
