/**
 * @file comment.c
 * @brief Which texts an XML comment can hold.
 */

#include <lh/core/web/xml/comment.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
web_xml_comment_accepts_text_without_double_dashes(lh_test_t *test)
{
    lh_str_view_t empty;

    lh_str_view_init_empty(&empty);
    lh_test_check(test, lh_web_xml_comment_is_valid(empty));
    lh_test_check(test, lh_web_xml_comment_is_valid(lh_str_view_lit(" a - b ")));
    lh_test_check(test, lh_web_xml_comment_is_valid(lh_str_view_lit("-a")));
}

lh_void
web_xml_comment_refuses_double_dashes_and_a_dash_at_the_end(lh_test_t *test)
{
    lh_test_check(test, !lh_web_xml_comment_is_valid(lh_str_view_lit("a--b")));
    lh_test_check(test, !lh_web_xml_comment_is_valid(lh_str_view_lit("a-")));
    lh_test_check(test, !lh_web_xml_comment_is_valid(lh_str_view_lit("-")));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(web_xml_comment, accepts_text_without_double_dashes),
    lh_test_entry_of(web_xml_comment, refuses_double_dashes_and_a_dash_at_the_end),
};

const lh_test_list_t lh_core_web_xml_comment_tests = lh_test_list_initializer(entries);
