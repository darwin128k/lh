/**
 * @file node.c
 * @brief ::lh_xlsx_node_*: what the workbook parts ask of an XML node.
 */

#include <lh/core/web/xml.h>
#include <lh/core/xlsx/node.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* A parsed document that stays where it was initialized: a node must not move. */
struct document
{
    lh_web_xml_node_t node;
};

typedef struct document document_t;

lh_void
node_document_init(document_t *self, const lh_test_string_t text)
{
    const document_t zero = {0};

    *self = zero;

    lh_str_view_t view;

    lh_str_view_init_by_size(&view, text.data, text.size);
    lh_web_xml_node_init(&self->node);
    lh_web_xml_reader_t reader;
    lh_web_xml_reader_init(&reader, view);
    lh_web_xml_reader_read(&reader, &self->node);
}

lh_void
node_document_deinit(document_t *self)
{
    lh_web_xml_node_deinit(&self->node);
}

/* Everything ::lh_xlsx_node_append_content appends for @p node. */
lh_test_string_t
appended(const lh_web_xml_node_t *node)
{
    lh_str_t out;

    lh_str_init(&out);
    lh_xlsx_node_append_content(&out, node);
    lh_test_string_t result =
        lh_test_string_from_bytes(lh_str_get_data(&out), lh_str_get_size(&out));
    lh_str_deinit(&out);
    return result;
}

lh_void
xlsx_node_is_element_takes_elements_and_empty_elements_of_that_name(lh_test_t *test)
{
    document_t document;

    node_document_init(
        &document, lh_test_string_from("<root><a/><a>x</a><b/><!--a--><![CDATA[a]]>text</root>"));
    const lh_web_xml_node_t *root = lh_web_xml_node_get_first_child(&document.node);

    lh_test_require_ne(test, root, lh_null);
    const lh_web_xml_node_t *first = lh_web_xml_node_get_first_child(root);
    lh_test_require_ne(test, first, lh_null);
    lh_test_check(test, lh_xlsx_node_is_element(first, lh_str_view_lit("a")));

    const lh_web_xml_node_t *second = lh_web_xml_node_get_next_child(root, first);
    lh_test_require_ne(test, second, lh_null);
    lh_test_check(test, lh_xlsx_node_is_element(second, lh_str_view_lit("a")));

    const lh_web_xml_node_t *third = lh_web_xml_node_get_next_child(root, second);
    lh_test_require_ne(test, third, lh_null);
    lh_test_check(test, lh_xlsx_node_is_element(third, lh_str_view_lit("b")));
    lh_test_check(test, !lh_xlsx_node_is_element(third, lh_str_view_lit("a")));

    /* A comment, a CDATA section and character data are not elements. */
    const lh_web_xml_node_t *comment = lh_web_xml_node_get_next_child(root, third);
    lh_test_require_ne(test, comment, lh_null);
    lh_test_check(test, !lh_xlsx_node_is_element(comment, lh_str_view_lit("a")));

    const lh_web_xml_node_t *cdata = lh_web_xml_node_get_next_child(root, comment);
    lh_test_require_ne(test, cdata, lh_null);
    lh_test_check(test, !lh_xlsx_node_is_element(cdata, lh_str_view_lit("a")));

    const lh_web_xml_node_t *data = lh_web_xml_node_get_next_child(root, cdata);
    lh_test_require_ne(test, data, lh_null);
    lh_test_check(test, !lh_xlsx_node_is_element(data, lh_str_view_lit("text")));
    node_document_deinit(&document);
}

lh_void
xlsx_node_find_child_takes_the_first_element_with_that_name(lh_test_t *test)
{
    document_t document;

    node_document_init(&document,
                       lh_test_string_from("<root>text<a id=\"1\"/><!--a--><a id=\"2\"/></root>"));
    const lh_web_xml_node_t *root = lh_web_xml_node_get_first_child(&document.node);

    lh_test_require_ne(test, root, lh_null);
    const lh_web_xml_node_t *found = lh_xlsx_node_find_child(root, lh_str_view_lit("a"));

    lh_test_require_ne(test, found, lh_null);
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_xlsx_node_get_attr(found, lh_str_view_lit("id"))), "1");
    lh_test_check_eq(test, lh_xlsx_node_find_child(root, lh_str_view_lit("b")), lh_null);
    lh_test_check_eq(test, lh_xlsx_node_find_child(found, lh_str_view_lit("a")), lh_null);
    node_document_deinit(&document);
}

lh_void
xlsx_node_is_character_data_takes_text_and_cdata_only(lh_test_t *test)
{
    document_t document;

    node_document_init(&document,
                       lh_test_string_from("<root>text<a/><!--c--><![CDATA[cd]]><?pi x?></root>"));
    const lh_web_xml_node_t *root = lh_web_xml_node_get_first_child(&document.node);

    lh_test_require_ne(test, root, lh_null);
    const lh_web_xml_node_t *data = lh_web_xml_node_get_first_child(root);
    lh_test_require_ne(test, data, lh_null);
    lh_test_check(test, lh_xlsx_node_is_character_data(data));

    const lh_web_xml_node_t *element = lh_web_xml_node_get_next_child(root, data);
    lh_test_require_ne(test, element, lh_null);
    lh_test_check(test, !lh_xlsx_node_is_character_data(element));

    const lh_web_xml_node_t *comment = lh_web_xml_node_get_next_child(root, element);
    lh_test_require_ne(test, comment, lh_null);
    lh_test_check(test, !lh_xlsx_node_is_character_data(comment));

    const lh_web_xml_node_t *cdata = lh_web_xml_node_get_next_child(root, comment);
    lh_test_require_ne(test, cdata, lh_null);
    lh_test_check(test, lh_xlsx_node_is_character_data(cdata));

    const lh_web_xml_node_t *pi = lh_web_xml_node_get_next_child(root, cdata);
    lh_test_require_ne(test, pi, lh_null);
    lh_test_check(test, !lh_xlsx_node_is_character_data(pi));
    node_document_deinit(&document);
}

lh_void
xlsx_node_get_content_is_the_first_character_data_child(lh_test_t *test)
{
    document_t document;

    node_document_init(
        &document, lh_test_string_from("<root><v>12</v><w/><x></x><y><!--c-->tail</y><z>a<e/>b</z>"
                                       "<c><![CDATA[cd]]></c><d>a<![CDATA[b]]>c</d></root>"));
    const lh_web_xml_node_t *root = lh_web_xml_node_get_first_child(&document.node);

    lh_test_require_ne(test, root, lh_null);
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_xlsx_node_find_child_content(root, lh_str_view_lit("v"))),
        "12");
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_xlsx_node_find_child_content(root, lh_str_view_lit("w"))),
        "");
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_xlsx_node_find_child_content(root, lh_str_view_lit("x"))),
        "");
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_xlsx_node_find_child_content(root, lh_str_view_lit("y"))),
        "tail");
    /* Only the first character-data child: what follows an element is not
       joined in. */
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_xlsx_node_find_child_content(root, lh_str_view_lit("z"))),
        "a");
    /* A CDATA section is character data like text is. */
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_xlsx_node_find_child_content(root, lh_str_view_lit("c"))),
        "cd");
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_xlsx_node_find_child_content(root, lh_str_view_lit("d"))),
        "a");
    lh_test_check_string_eq(
        test,
        lh_test_string_from_view(lh_xlsx_node_find_child_content(root, lh_str_view_lit("none"))),
        "");
    node_document_deinit(&document);
}

lh_void
xlsx_node_append_content_joins_every_character_data_child(lh_test_t *test)
{
    document_t document;

    node_document_init(
        &document,
        lh_test_string_from("<root><d>a<![CDATA[b]]>c</d><e><!--c-->x<e2/>y</e><f/></root>"));
    const lh_web_xml_node_t *root = lh_web_xml_node_get_first_child(&document.node);

    lh_test_require_ne(test, root, lh_null);
    const lh_web_xml_node_t *joined = lh_xlsx_node_find_child(root, lh_str_view_lit("d"));
    const lh_web_xml_node_t *mixed = lh_xlsx_node_find_child(root, lh_str_view_lit("e"));
    const lh_web_xml_node_t *empty = lh_xlsx_node_find_child(root, lh_str_view_lit("f"));

    lh_test_require_ne(test, joined, lh_null);
    lh_test_require_ne(test, mixed, lh_null);
    lh_test_require_ne(test, empty, lh_null);
    lh_test_check_string_eq(test, appended(joined), "abc");
    /* An element and a comment between two texts do not break the join. */
    lh_test_check_string_eq(test, appended(mixed), "xy");
    lh_test_check_string_eq(test, appended(empty), "");
    node_document_deinit(&document);
}

lh_void
xlsx_node_append_content_appends_to_what_the_string_already_holds(lh_test_t *test)
{
    document_t document;

    node_document_init(&document, lh_test_string_from("<root><t>two</t></root>"));
    const lh_web_xml_node_t *root = lh_web_xml_node_get_first_child(&document.node);

    lh_test_require_ne(test, root, lh_null);
    lh_str_t out;

    lh_str_init(&out);
    lh_str_append_view(&out, lh_str_view_lit("one "));
    lh_xlsx_node_append_content(&out, lh_xlsx_node_find_child(root, lh_str_view_lit("t")));
    lh_test_check_chars_eq(test, lh_str_get_data(&out), lh_str_get_size(&out), "one two");
    lh_str_deinit(&out);
    node_document_deinit(&document);
}

lh_void
xlsx_node_get_content_decodes_what_the_reader_decoded(lh_test_t *test)
{
    document_t document;

    node_document_init(&document, lh_test_string_from("<root><t>a &amp; b &#105;</t></root>"));
    const lh_web_xml_node_t *root = lh_web_xml_node_get_first_child(&document.node);

    lh_test_require_ne(test, root, lh_null);
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_xlsx_node_find_child_content(root, lh_str_view_lit("t"))),
        "a & b i");
    node_document_deinit(&document);
}

lh_void
xlsx_node_get_attr_is_the_value_or_nothing(lh_test_t *test)
{
    document_t document;

    node_document_init(&document, lh_test_string_from("<c r=\"A1\" t=\"s\" quoted=\"a &lt; b\"/>"));
    const lh_web_xml_node_t *cell = lh_web_xml_node_get_first_child(&document.node);

    lh_test_require_ne(test, cell, lh_null);
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_xlsx_node_get_attr(cell, lh_str_view_lit("r"))), "A1");
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_xlsx_node_get_attr(cell, lh_str_view_lit("t"))), "s");
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_xlsx_node_get_attr(cell, lh_str_view_lit("quoted"))),
        "a < b");
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_xlsx_node_get_attr(cell, lh_str_view_lit("s"))), "");
    node_document_deinit(&document);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(xlsx_node, is_element_takes_elements_and_empty_elements_of_that_name),
    lh_test_entry_of(xlsx_node, find_child_takes_the_first_element_with_that_name),
    lh_test_entry_of(xlsx_node, is_character_data_takes_text_and_cdata_only),
    lh_test_entry_of(xlsx_node, get_content_is_the_first_character_data_child),
    lh_test_entry_of(xlsx_node, append_content_joins_every_character_data_child),
    lh_test_entry_of(xlsx_node, append_content_appends_to_what_the_string_already_holds),
    lh_test_entry_of(xlsx_node, get_content_decodes_what_the_reader_decoded),
    lh_test_entry_of(xlsx_node, get_attr_is_the_value_or_nothing),
};

const lh_test_list_t lh_core_xlsx_node_tests = lh_test_list_initializer(entries);
