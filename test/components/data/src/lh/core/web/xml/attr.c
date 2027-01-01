/**
 * @file attr.c
 * @brief ::lh_web_xml_attr_t: an owned name and value, linked into an element.
 */

#include <lh/core/web/xml/attr.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
attr_text_of(const lh_str_t *text)
{
    return lh_test_string_from_bytes(lh_str_get_data(text) ? lh_str_get_data(text) : "",
                                     lh_str_get_size(text));
}

lh_void
web_xml_attr_init_is_empty_and_not_bare(lh_test_t *test)
{
    lh_web_xml_attr_t attr;

    lh_web_xml_attr_init(&attr);
    lh_test_check(test, lh_str_is_empty(lh_web_xml_attr_get_name(&attr)));
    lh_test_check(test, lh_str_is_empty(lh_web_xml_attr_get_value(&attr)));
    lh_test_check(test, !lh_web_xml_attr_get_bare(&attr));
    lh_web_xml_attr_deinit(&attr);
}

lh_void
web_xml_attr_copies_name_and_value(lh_test_t *test)
{
    lh_web_xml_attr_t *attr = lh_web_xml_attr_create();
    lh_test_string_t name = lh_test_string_from("lang");
    lh_test_string_t value = lh_test_string_from("ru");

    lh_web_xml_attr_set_bare(attr, lh_bool_true);
    lh_web_xml_attr_set_name(attr, lh_str_view_lit("lang"));
    lh_web_xml_attr_set_value(attr, lh_str_view_lit("ru"));
    lh_test_check_strings_eq(test, attr_text_of(lh_web_xml_attr_get_name(attr)), name);
    lh_test_check_strings_eq(test, attr_text_of(lh_web_xml_attr_get_value(attr)), value);
    /* A value makes the attribute a `name="value"` pair again. */
    lh_test_check(test, !lh_web_xml_attr_get_bare(attr));
    lh_web_xml_attr_destroy(attr);
}

lh_void
web_xml_attr_is_found_again_from_its_link(lh_test_t *test)
{
    lh_web_xml_attr_t *attr = lh_web_xml_attr_create();

    lh_test_check_eq(test, lh_web_xml_attr_get_by_link_mut(lh_web_xml_attr_get_link_mut(attr)),
                     attr);
    lh_test_check_eq(test, lh_web_xml_attr_get_by_link(lh_web_xml_attr_get_link(attr)), attr);
    lh_web_xml_attr_destroy(attr);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(web_xml_attr, init_is_empty_and_not_bare),
    lh_test_entry_of(web_xml_attr, copies_name_and_value),
    lh_test_entry_of(web_xml_attr, is_found_again_from_its_link),
};

const lh_test_list_t lh_core_web_xml_attr_tests = lh_test_list_initializer(entries);
