/**
 * @file escape.c
 * @brief XML escaping: which bytes become references in text and in attribute values.
 */

#include <lh/core/web/xml/escape.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
escape(const char *text, lh_bool_t in_attr)
{
    lh_str_t out;

    lh_str_init(&out);
    lh_str_view_t view;
    lh_str_view_init_by_size(&view, text, lh_test_text_get_size(text));
    lh_web_xml_escape_append(&out, view, in_attr);
    lh_test_string_t result = lh_test_string_from_bytes(
        lh_str_get_data(&out) ? lh_str_get_data(&out) : "", lh_str_get_size(&out));
    lh_str_deinit(&out);
    return result;
}

lh_void
web_xml_escape_entities_depend_on_the_context(lh_test_t *test)
{
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_web_xml_escape_get_entity('&', lh_bool_false)), "&amp;");
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_web_xml_escape_get_entity('<', lh_bool_false)), "&lt;");
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_web_xml_escape_get_entity('>', lh_bool_false)), "&gt;");
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_web_xml_escape_get_entity('"', lh_bool_false)), "");
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_web_xml_escape_get_entity('&', lh_bool_true)), "&amp;");
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_web_xml_escape_get_entity('<', lh_bool_true)), "&lt;");
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_web_xml_escape_get_entity('"', lh_bool_true)), "&quot;");
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_web_xml_escape_get_entity('>', lh_bool_true)), "");
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_web_xml_escape_get_entity('a', lh_bool_true)), "");
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_web_xml_escape_get_entity('\r', lh_bool_false)), "&#13;");
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_web_xml_escape_get_entity('\n', lh_bool_false)), "");
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_web_xml_escape_get_entity('\t', lh_bool_true)), "&#9;");
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_web_xml_escape_get_entity('\n', lh_bool_true)), "&#10;");
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_web_xml_escape_get_entity('\r', lh_bool_true)), "&#13;");
}

lh_void
web_xml_escape_is_needed_follows_the_entities(lh_test_t *test)
{
    lh_test_check(test, lh_web_xml_escape_is_needed('<', lh_bool_false));
    lh_test_check(test, !lh_web_xml_escape_is_needed('"', lh_bool_false));
    lh_test_check(test, lh_web_xml_escape_is_needed('"', lh_bool_true));
    lh_test_check(test, !lh_web_xml_escape_is_needed('\n', lh_bool_false));
    lh_test_check(test, lh_web_xml_escape_is_needed('\n', lh_bool_true));
}

lh_void
web_xml_escape_append_keeps_runs_and_replaces_specials(lh_test_t *test)
{
    lh_test_check_string_eq(test, escape("", lh_bool_false), "");
    lh_test_check_string_eq(test, escape("plain text", lh_bool_false), "plain text");
    lh_test_check_string_eq(test, escape("a<b>&\"c\"", lh_bool_false), "a&lt;b&gt;&amp;\"c\"");
    lh_test_check_string_eq(test, escape("a<b>&\"c\"", lh_bool_true), "a&lt;b>&amp;&quot;c&quot;");
    lh_test_check_string_eq(test, escape("\xc3\xa9<", lh_bool_false), "\xc3\xa9&lt;");
    lh_test_check_string_eq(test, escape("a\r\nb\tc", lh_bool_false), "a&#13;\nb\tc");
    lh_test_check_string_eq(test, escape("a\r\nb\tc", lh_bool_true), "a&#13;&#10;b&#9;c");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(web_xml_escape, entities_depend_on_the_context),
    lh_test_entry_of(web_xml_escape, is_needed_follows_the_entities),
    lh_test_entry_of(web_xml_escape, append_keeps_runs_and_replaces_specials),
};

const lh_test_list_t lh_core_web_xml_escape_tests = lh_test_list_initializer(entries);
