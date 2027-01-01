/**
 * @file name.c
 * @brief Which names the XML writer accepts and the reader reads.
 */

#include <lh/core/web/xml/name.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
web_xml_name_start_and_name_characters(lh_test_t *test)
{
    lh_test_check(test, lh_web_xml_name_is_start_char('a'));
    lh_test_check(test, lh_web_xml_name_is_start_char('_'));
    lh_test_check(test, lh_web_xml_name_is_start_char(':'));
    lh_test_check(test, lh_web_xml_name_is_start_char('\xc3'));
    lh_test_check(test, !lh_web_xml_name_is_start_char('1'));
    lh_test_check(test, !lh_web_xml_name_is_start_char('-'));
    lh_test_check(test, lh_web_xml_name_is_char('1'));
    lh_test_check(test, lh_web_xml_name_is_char('-'));
    lh_test_check(test, lh_web_xml_name_is_char('.'));
    lh_test_check(test, !lh_web_xml_name_is_char(' '));
    lh_test_check(test, !lh_web_xml_name_is_char('='));
    lh_test_check(test, !lh_web_xml_name_is_char('/'));
}

lh_void
web_xml_name_accepts_the_name_production(lh_test_t *test)
{
    lh_test_check(test, lh_web_xml_name_is_valid(lh_str_view_lit("a")));
    lh_test_check(test, lh_web_xml_name_is_valid(lh_str_view_lit("xml:lang")));
    lh_test_check(test, lh_web_xml_name_is_valid(lh_str_view_lit("_x.y-z1")));
    lh_test_check(test, lh_web_xml_name_is_valid(lh_str_view_lit("data-id")));
    lh_test_check(test, lh_web_xml_name_is_valid(lh_str_view_lit("\xd0\xb8\xd0\xbc\xd1\x8f")));
}

lh_void
web_xml_name_rejects_everything_else(lh_test_t *test)
{
    lh_str_view_t empty;

    lh_str_view_init_empty(&empty);
    lh_test_check(test, !lh_web_xml_name_is_valid(empty));
    lh_test_check(test, !lh_web_xml_name_is_valid(lh_str_view_lit("1a")));
    lh_test_check(test, !lh_web_xml_name_is_valid(lh_str_view_lit("-a")));
    lh_test_check(test, !lh_web_xml_name_is_valid(lh_str_view_lit(".a")));
    lh_test_check(test, !lh_web_xml_name_is_valid(lh_str_view_lit("a b")));
    lh_test_check(test, !lh_web_xml_name_is_valid(lh_str_view_lit("a>")));
    lh_test_check(test, !lh_web_xml_name_is_valid(lh_str_view_lit("a\"")));
    lh_test_check(test, !lh_web_xml_name_is_valid(lh_str_view_lit("a?")));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(web_xml_name, start_and_name_characters),
    lh_test_entry_of(web_xml_name, accepts_the_name_production),
    lh_test_entry_of(web_xml_name, rejects_everything_else),
};

const lh_test_list_t lh_core_web_xml_name_tests = lh_test_list_initializer(entries);
