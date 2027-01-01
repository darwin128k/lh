/**
 * @file char.c
 * @brief Which code points XML allows (the `Char` production).
 */

#include <lh/core/web/xml/char.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
web_xml_char_allows_tab_line_ends_and_text(lh_test_t *test)
{
    lh_test_check(test, lh_web_xml_char_is_valid(0x9U));
    lh_test_check(test, lh_web_xml_char_is_valid(0xAU));
    lh_test_check(test, lh_web_xml_char_is_valid(0xDU));
    lh_test_check(test, lh_web_xml_char_is_valid(0x20U));
    lh_test_check(test, lh_web_xml_char_is_valid(0xD7FFU));
    lh_test_check(test, lh_web_xml_char_is_valid(0xE000U));
    lh_test_check(test, lh_web_xml_char_is_valid(0xFFFDU));
    lh_test_check(test, lh_web_xml_char_is_valid(0x10000U));
    lh_test_check(test, lh_web_xml_char_is_valid(0x10FFFFU));
}

lh_void
web_xml_char_refuses_controls_surrogates_and_non_characters(lh_test_t *test)
{
    lh_test_check(test, !lh_web_xml_char_is_valid(0x0U));
    lh_test_check(test, !lh_web_xml_char_is_valid(0x8U));
    lh_test_check(test, !lh_web_xml_char_is_valid(0x1FU));
    lh_test_check(test, !lh_web_xml_char_is_valid(0xD800U));
    lh_test_check(test, !lh_web_xml_char_is_valid(0xDFFFU));
    lh_test_check(test, !lh_web_xml_char_is_valid(0xFFFEU));
    lh_test_check(test, !lh_web_xml_char_is_valid(0xFFFFU));
    lh_test_check(test, !lh_web_xml_char_is_valid(0x110000U));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(web_xml_char, allows_tab_line_ends_and_text),
    lh_test_entry_of(web_xml_char, refuses_controls_surrogates_and_non_characters),
};

const lh_test_list_t lh_core_web_xml_char_tests = lh_test_list_initializer(entries);
