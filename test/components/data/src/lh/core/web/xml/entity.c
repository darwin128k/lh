/**
 * @file entity.c
 * @brief The five entities XML predefines.
 */

#include <lh/core/web/xml/entity.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
web_xml_entity_knows_the_five_predefined(lh_test_t *test)
{
    lh_test_check_eq(test, lh_web_xml_entity_get_char(lh_str_view_lit("lt")), '<');
    lh_test_check_eq(test, lh_web_xml_entity_get_char(lh_str_view_lit("gt")), '>');
    lh_test_check_eq(test, lh_web_xml_entity_get_char(lh_str_view_lit("amp")), '&');
    lh_test_check_eq(test, lh_web_xml_entity_get_char(lh_str_view_lit("quot")), '"');
    lh_test_check_eq(test, lh_web_xml_entity_get_char(lh_str_view_lit("apos")), '\'');
}

lh_void
web_xml_entity_anything_else_is_nul(lh_test_t *test)
{
    lh_str_view_t empty;

    lh_str_view_init_empty(&empty);
    lh_test_check_eq(test, lh_web_xml_entity_get_char(empty), '\0');
    lh_test_check_eq(test, lh_web_xml_entity_get_char(lh_str_view_lit("LT")), '\0');
    lh_test_check_eq(test, lh_web_xml_entity_get_char(lh_str_view_lit("nbsp")), '\0');
    lh_test_check_eq(test, lh_web_xml_entity_get_char(lh_str_view_lit("ampx")), '\0');
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(web_xml_entity, knows_the_five_predefined),
    lh_test_entry_of(web_xml_entity, anything_else_is_nul),
};

const lh_test_list_t lh_core_web_xml_entity_tests = lh_test_list_initializer(entries);
