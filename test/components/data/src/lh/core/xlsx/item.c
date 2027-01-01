/**
 * @file item.c
 * @brief ::lh_xlsx_item_append_text: one run of text, rich-text runs, and what
 *        inside an item is not its text.
 */

#include <lh/core/web/xml.h>
#include <lh/core/xlsx/item.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

struct document
{
    lh_web_xml_node_t node;
};

typedef struct document document_t;

lh_void
item_document_init(document_t *self, const lh_test_string_t text)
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
item_document_deinit(document_t *self)
{
    lh_web_xml_node_deinit(&self->node);
}

/* The text of the first <si> of @p text. */
lh_test_string_t
item_text(const char *text)
{
    lh_test_string_t xml = lh_test_string_from("<sst>");
    lh_test_string_append(&xml, text);
    lh_test_string_append(&xml, "</sst>");
    document_t document;
    item_document_init(&document, xml);
    const lh_web_xml_node_t *sst = lh_web_xml_node_get_first_child(&document.node);
    lh_str_t out;

    lh_str_init(&out);
    lh_xlsx_item_append_text(&out, lh_web_xml_node_get_first_child(sst));
    lh_test_string_t result =
        lh_test_string_from_bytes(lh_str_get_data(&out), lh_str_get_size(&out));
    lh_str_deinit(&out);
    item_document_deinit(&document);
    return result;
}

lh_void
xlsx_item_one_run_of_text(lh_test_t *test)
{
    lh_test_check_string_eq(test, item_text("<si><t>plain</t></si>"), "plain");
    lh_test_check_string_eq(test, item_text("<si><t/></si>"), "");
    lh_test_check_string_eq(test, item_text("<si/>"), "");
}

lh_void
xlsx_item_rich_text_runs_are_joined_in_order(lh_test_t *test)
{
    lh_test_check_string_eq(test,
                            item_text("<si><r><rPr><b/><sz val=\"11\"/></rPr><t>Е</t></r>"
                                      "<r><t>гор</t></r></si>"),
                            "Егор");
    /* A run's own <t> may be empty, and a direct <t> mixes with runs. */
    lh_test_check_string_eq(test, item_text("<si><t>a</t><r><t/></r><r><t>b</t></r></si>"), "ab");
}

lh_void
xlsx_item_cdata_and_text_in_one_run_are_one_string(lh_test_t *test)
{
    lh_test_check_string_eq(test, item_text("<si><t><![CDATA[cdata]]></t></si>"), "cdata");
    lh_test_check_string_eq(test, item_text("<si><t>a<![CDATA[b]]>c</t></si>"), "abc");
    lh_test_check_string_eq(test, item_text("<si><r><t><![CDATA[x]]></t></r><r><t>y</t></r></si>"),
                            "xy");
    /* A CDATA section that is not inside a <t> is not the string. */
    lh_test_check_string_eq(test, item_text("<si><![CDATA[loose]]><t>t</t></si>"), "t");
}

lh_void
xlsx_item_what_is_not_the_text_of_the_item_is_left_out(lh_test_t *test)
{
    /* The phonetic guide Excel writes for East Asian text is not the string. */
    lh_test_check_string_eq(
        test, item_text("<si><t>Tokyo</t><rPh sb=\"0\" eb=\"1\"><t>TOKYO</t></rPh></si>"), "Tokyo");
    /* Neither are comments, nor a <t> nested deeper than a run. */
    lh_test_check_string_eq(test, item_text("<si><!--c--><t>a</t></si>"), "a");
    lh_test_check_string_eq(test, item_text("<si><r><x><t>deep</t></x></r></si>"), "");
}

lh_void
xlsx_item_appends_to_what_the_string_already_holds(lh_test_t *test)
{
    document_t document;

    item_document_init(&document,
                       lh_test_string_from("<sst><si><t>one</t></si><si><t>two</t></si></sst>"));
    const lh_web_xml_node_t *sst = lh_web_xml_node_get_first_child(&document.node);
    const lh_web_xml_node_t *first = lh_web_xml_node_get_first_child(sst);
    const lh_web_xml_node_t *second = lh_web_xml_node_get_next_child(sst, first);
    lh_str_t out;

    lh_str_init(&out);
    lh_str_append_view(&out, lh_str_view_lit("zero "));
    lh_xlsx_item_append_text(&out, first);
    lh_xlsx_item_append_text(&out, second);
    lh_test_check_chars_eq(test, lh_str_get_data(&out), lh_str_get_size(&out), "zero onetwo");
    lh_str_deinit(&out);
    item_document_deinit(&document);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(xlsx_item, one_run_of_text),
    lh_test_entry_of(xlsx_item, rich_text_runs_are_joined_in_order),
    lh_test_entry_of(xlsx_item, cdata_and_text_in_one_run_are_one_string),
    lh_test_entry_of(xlsx_item, what_is_not_the_text_of_the_item_is_left_out),
    lh_test_entry_of(xlsx_item, appends_to_what_the_string_already_holds),
};

const lh_test_list_t lh_core_xlsx_item_tests = lh_test_list_initializer(entries);
